// SPDX-License-Identifier: GPL-3.0-or-later
// The note area, ruler, keys and velocity lane. Reads the document and gives it finished edits.
// Sections: view state / playhead / preview / coordinates / gestures / painting.
#pragma once
#include "Core.h"
#include "Look.h"
#include "Tuning.h"
#include <set>

namespace loimi::roll {
struct RollView final:Component,private ScrollBar::Listener,private FocusChangeListener {
    Document& doc;
    Tuning tuning;
    Scale scale;
    Tool tool=Tool::select;
    int grid=beat/4;                        // 1 is free timing
    std::set<std::uint64_t> selection;
    std::function<void()> onChange;         // document, selection, tool or zoom changed
    std::function<void(Point<int>)> onPalette,onPaletteDrag,onPaletteRelease;
    std::function<void(String)> onMessage;

    // Requests to hear a note. The host makes the sound. Every start is followed by one stop.
    std::function<void(int pitch,int velocity,int instrument)> onPreviewStart;
    std::function<void()> onPreviewStop;

    explicit RollView(Document& d):doc(d){
        Desktop::getInstance().addFocusChangeListener(this);
        setWantsKeyboardFocus(true);
        for(auto* b:{&across,&down}){addAndMakeVisible(*b);b->setAutoHide(false);b->addListener(this);}
        across.setColour(ScrollBar::thumbColourId,colour::barLine);
        down.setColour(ScrollBar::thumbColourId,colour::barLine);
    }

    ~RollView()override{
        Desktop::getInstance().removeFocusChangeListener(this);
        stopPreview();
    }

    // ---- view state -------------------------------------------------------------------------
    double beatWidth=120,rowHeight=22;      // zoom, logical pixels
    double left=0,top=0;                    // scroll, logical pixels

    void setTool(Tool t){if(velocity.active())setVelocity(false);tool=t;setMouseCursor(toolCursor(t));changed();}
    void setGrid(int g){grid=g;changed();}
    void setTuning(const Tuning& t){tuning=t;resized();changed();}
    void zoomTime(double factor,int x){
        const double at=timeAt(x);
        beatWidth=jlimit(12.,1200.,beatWidth*factor);
        left=at*beatWidth/beat-(x-roll.getX());scrolled();
    }
    void zoomPitch(double factor,int y){
        const double at=(y-roll.getY()+top)/rowHeight;
        rowHeight=jlimit(8.,48.,rowHeight*factor);
        top=at*rowHeight-(y-roll.getY());scrolled();
    }
    void fit(){
        const auto& notes=doc.notes();
        int low=60,high=72,end=doc.length();
        if(!notes.empty()){
            low=high=notes[0].pitch;
            for(auto& n:notes){low=std::min(low,n.pitch);high=std::max(high,n.pitch);end=std::max(end,n.end());}
        }
        beatWidth=jlimit(12.,1200.,double(roll.getWidth()-12)*beat/end);
        rowHeight=jlimit(14.,28.,double(roll.getHeight())/(high-low+5));
        left=0;top=(scale.rows-1-(low+high)/2.+.5)*rowHeight-roll.getHeight()/2.;scrolled();
    }
    void undo(){finishGesture();doc.undo();selectChanged();}
    void redo(){finishGesture();doc.redo();selectChanged();}
    Notes selected()const{
        Notes out;
        for(auto& n:doc.notes())if(selection.count(n.id))out.push_back(n);
        return out;
    }
    void eraseSelected(){commit({"Poisto",selected(),{}});}
    void duplicateSelected(){
        const auto source=selected();
        if(source.empty())return;
        const int distance=duplicateDistance(source);
        for(auto& n:source)if(n.start+distance>=doc.length()){message("Kopio ei mahdu patterniin.");return;}
        commitCopy(moveNotes(source,distance,0,doc.length(),scale.rows));
        reveal();
    }

    // ---- playhead ---------------------------------------------------------------------------
    // Local time in pulses, or nothing when stopped. The host has already wrapped the loop.
    // Message thread only. Only ever changes what is shown.
    void setPlayhead(std::optional<double> pulses){
        if(pulses==playhead)return;
        repaintPlayhead();playhead=pulses;
        if(!followPlayhead())repaintPlayhead();
    }
    std::optional<double> getPlayhead()const{return playhead;}
    void setFollow(bool on){follow=on;followPlayhead();changed();}
    bool isFollowing()const{return follow;}

    // ---- preview ----------------------------------------------------------------------------
    std::optional<int> previewing()const{return sounding;}
    // Drops an unfinished drag without an edit and ends the preview. Safe to call at any time.
    void cancel(){
        stopPreview();
        if(drag==Drag::none)return;
        drag=Drag::none;draft={};prune();
        setMouseCursor(toolCursor(tool));changed();
    }
    VelocityMode velocity;
    bool keepRows=false;
    void refreshVelocity(){
        keepRows=true;resized();keepRows=false;
        setMouseCursor(velocity.active()?MouseCursor(MouseCursor::UpDownResizeCursor):toolCursor(tool));
        changed();
    }
    void setVelocity(bool on){
        if(drag!=Drag::none)cancel();
        velocity={};velocity.locked=on;refreshVelocity();
    }
    bool keyStateChanged(bool downNow)override{
        if(!downNow&&velocity.held&&!KeyPress::isKeyCurrentlyDown('V')){
            velocity.release(juce::Time::getMillisecondCounterHiRes());
            if(!velocity.active()&&drag==Drag::velocity)finishGesture();
            refreshVelocity();
        }
        return false;
    }
    bool keyPressed(const KeyPress& k)override{
        if(k.isKeyCode('V')&&k.getModifiers().withoutMouseButtons().getRawFlags()==0){
            if(!velocity.held&&drag==Drag::none){
                velocity.press(juce::Time::getMillisecondCounterHiRes());refreshVelocity();
            }
            return true;
        }
        if(k.isKeyCode(KeyPress::escapeKey)&&velocity.active()&&drag==Drag::none){
            setVelocity(false);return true;
        }
        if(!k.isKeyCode(KeyPress::escapeKey)||drag==Drag::none)return false;
        cancel();return true;
    }
    void focusLost(FocusChangeType)override{
        hushPreview();
        if(velocity.held){velocity.held=false;if(drag==Drag::velocity)cancel();refreshVelocity();}
    }

    // ---- coordinates ------------------------------------------------------------------------
    static constexpr int keysWidth=64,rulerHeight=30,bar=16;
    juce::Rectangle<int> roll,ruler,keys,lane;
    ScrollBar across{false},down{true};

    double xOf(double t)const{return roll.getX()+t*beatWidth/beat-left;}
    double yOf(int pitch)const{return roll.getY()+(scale.rows-1-pitch)*rowHeight-top;}
    double timeAt(double x)const{return (x-roll.getX()+left)*beat/beatWidth;}
    int pitchAt(double y)const{
        return jlimit(0,scale.rows-1,scale.rows-1-int(std::floor((y-roll.getY()+top)/rowHeight)));
    }
    juce::Rectangle<float> noteBounds(const Note& n)const{
        return {float(xOf(n.start)),float(yOf(n.pitch)),float(std::max(3.,n.length*beatWidth/beat)),float(rowHeight)};
    }
    enum class Zone{none,body,left,right};
    struct Hit{Note note;Zone zone=Zone::none;explicit operator bool()const{return zone!=Zone::none;}};
    Hit hitAt(Point<float> p)const{
        Hit found;
        auto look=[&](bool outside){
            for(auto& n:doc.notes()){
                const auto r=noteBounds(n);
                if(p.y<r.getY()||p.y>=r.getBottom())continue;
                // Later notes are drawn on top, selected ones above them all.
                if(found&&selection.count(found.note.id)&&!selection.count(n.id))continue;
                if(outside){
                    if(p.x>=r.getX()-tuning.outerGrip&&p.x<r.getX())found={n,Zone::left};
                    else if(p.x>=r.getRight()&&p.x<r.getRight()+tuning.outerGrip)found={n,Zone::right};
                }else if(p.x>=r.getX()&&p.x<r.getRight()){
                    const float grip=std::min(float(tuning.grip),r.getWidth()*.3f);
                    found={n,p.x<r.getX()+grip?Zone::left:p.x>=r.getRight()-grip?Zone::right:Zone::body};
                }
            }
        };
        look(false);
        if(!found&&!velocity.active())look(true);
        return found;
    }
    // One velocity bar per note. Bars that would cover each other are set side by side.
    struct Bar{Note note;juce::Rectangle<float> area;};
    static constexpr int barStep=9,barWidth=7;
    std::vector<Bar> bars()const{
        std::vector<Bar> out;
        float free=-1e9f;
        for(auto& n:visibleNotes()){
            const float natural=float(xOf(n.start))+1,x=jlimit(natural,natural+6*barStep,free);
            free=x+barStep;
            const float h=float(lane.getHeight()-8)*n.velocity/127.f;
            out.push_back({n,{x,lane.getBottom()-h,float(barWidth),h}});
        }
        return out;
    }

    // ---- gestures ---------------------------------------------------------------------------
    // A drag never touches the document. It fills "draft", which becomes one edit on release.
    enum class Drag{none,wait,marquee,move,copy,left,right,draw,erase,velocity,pan,ruler,palette,keys};
    Drag drag=Drag::none;
    Edit draft;

    // Notes as they look now, in document order, with the unfinished edit applied.
    Notes visibleNotes()const{
        if(draft.before.empty()&&draft.after.empty())return doc.notes();
        Notes out;
        for(auto& n:doc.notes())
            if(std::none_of(draft.before.begin(),draft.before.end(),[&](const Note& b){return b.id==n.id;}))out.push_back(n);
        out.insert(out.end(),draft.after.begin(),draft.after.end());
        std::stable_sort(out.begin(),out.end(),[](const Note& a,const Note& b){
            return a.start!=b.start?a.start<b.start:a.pitch!=b.pitch?a.pitch<b.pitch:a.id<b.id;});
        return out;
    }

    void mouseDown(const MouseEvent& e)override{
        if(drag!=Drag::none)cancel();       // the release of the previous press never arrived
        hushed=false;
        const auto p=e.getPosition();
        from=last=now=e.position;fromTime=timeAt(from.x);fromPitch=pitchAt(from.y);
        fromLeft=left;fromTop=top;fromBeat=beatWidth;crossed=false;draft={};clicked={};
        if(velocity.held)velocity.used=true;
        if(e.mods.isMiddleButtonDown()){drag=Drag::pan;setMouseCursor(MouseCursor::DraggingHandCursor);return;}
        if(e.mods.isRightButtonDown()){
            if(roll.contains(p)||lane.contains(p)){drag=Drag::palette;if(onPalette)onPalette(p);}
            return;
        }
        if(ruler.contains(p))drag=Drag::ruler;
        else if(keys.contains(p)){drag=Drag::keys;previewKey();}
        else if(lane.contains(p))startVelocity();
        else if(roll.contains(p))startNotes(e.mods.isShiftDown());
        changed();
    }
    void mouseDrag(const MouseEvent& e)override{
        now=e.position;
        if(drag==Drag::none)return;
        if(drag==Drag::keys){previewKey();return;}
        if(!crossed&&now.getDistanceFrom(from)<tuning.threshold)return;
        crossed=true;
        if(drag==Drag::wait)drag=pending;
        autoScroll();
        const auto dt=[&](int g){return roundTo(roundToInt(timeAt(now.x)-fromTime),g);};
        const int dp=pitchAt(now.y)-fromPitch;
        switch(drag){
            case Drag::none:case Drag::wait:case Drag::keys:break;
            case Drag::palette:if(onPaletteDrag)onPaletteDrag(e.getPosition());return;
            case Drag::pan:left=fromLeft-(now.x-from.x);top=fromTop-(now.y-from.y);scrolled();return;
            case Drag::ruler:
                // Sideways scrolls, down zooms in, up zooms out.
                beatWidth=jlimit(12.,1200.,fromBeat*std::exp2((now.y-from.y)/80.));
                left=fromTime*beatWidth/beat-(now.x-roll.getX());scrolled();return;
            case Drag::marquee:dragMarquee();break;
            case Drag::move:case Drag::copy:
                draft.after=moveNotes(origin,dt(grid),dp,doc.length(),scale.rows);
                // Of a group only the grabbed note is heard.
                for(auto& n:draft.after)if(n.id==grabbed)preview(n);
                break;
            case Drag::left:case Drag::right:dragEdge(dt(1));break;
            case Drag::draw:dragDraw();break;
            case Drag::erase:eraseAlong(last,now);break;
            case Drag::velocity:dragVelocity();break;
        }
        last=now;changed();
    }
    std::function<void(int)> setStart;
    std::function<int()> getStart;
    void mouseUp(const MouseEvent& e)override{
        if(drag==Drag::ruler&&!crossed&&!e.mouseWasDraggedSinceMouseDown()&&setStart)
            setStart(std::clamp(int(fromTime)/trackerRow,0,std::max(0,(doc.length()-1)/trackerRow)));
        now=e.position;
        if(drag==Drag::palette&&onPaletteRelease)onPaletteRelease(e.getPosition());
        finishGesture();
    }
    void finishGesture(){
        const auto done=drag;
        stopPreview();
        drag=Drag::none;
        auto edit=std::move(draft);draft={};
        switch(done){
            case Drag::wait:if(clicked)selection={clicked.note.id};break;
            case Drag::move:if(crossed){edit.name="Siirto";commit(edit);}break;
            case Drag::left:case Drag::right:if(crossed){edit.name="Venytys";commit(edit);}break;
            case Drag::copy:
                if(crossed&&edit.after!=origin){
                    commitCopy(edit.after);
                    if(tuning.afterCopy)tool=Tool::select;
                }
                break;
            case Drag::draw:
                edit.name="Piirto";drawnLength=edit.after[0].length;commit(edit);
                selection={edit.after[0].id};break;
            case Drag::erase:edit.name="Poisto";commit(edit);break;
            case Drag::velocity:
                edit.name="Voimakkuus";
                if(!edit.after.empty())drawnVelocity=edit.after.back().velocity;
                commit(edit);break;
            default:break;
        }
        setMouseCursor(toolCursor(tool));changed();
    }
    void mouseMove(const MouseEvent& e)override{
        hover=roll.contains(e.getPosition())?hitAt(e.position):Hit{};
        if(lane.contains(e.getPosition()))if(auto b=barAt(e.position.x))hover={b->note,Zone::none};
        const bool edits=tool==Tool::select||(tool==Tool::draw&&tuning.drawOnNote==0);
        if(ruler.contains(e.getPosition()))setMouseCursor(MouseCursor::UpDownLeftRightResizeCursor);
        else if(lane.contains(e.getPosition()))setMouseCursor(MouseCursor::UpDownResizeCursor);
        else if(!roll.contains(e.getPosition()))setMouseCursor(MouseCursor::NormalCursor);
        else if(velocity.active())setMouseCursor(hover?MouseCursor::UpDownResizeCursor:MouseCursor::NormalCursor);
        else if(edits&&(hover.zone==Zone::left||hover.zone==Zone::right))setMouseCursor(MouseCursor::LeftRightResizeCursor);
        else setMouseCursor(toolCursor(tool));
        changed();
    }
    void mouseExit(const MouseEvent&)override{hover={};changed();}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        if(drag!=Drag::none)return;
        const auto p=e.getPosition();
        const double zoom=std::exp2(double(w.deltaY)*1.2);
        if(velocity.active()&&roll.contains(p)&&!e.mods.isCtrlDown()&&!e.mods.isShiftDown()&&w.deltaY!=0){
            auto hit=hitAt(e.position);
            if(hit){
                velocity.used=true;
                hover=hit;
                if(!selection.count(hit.note.id))selection={hit.note.id};
                auto before=selected();
                commit({"Voimakkuus",before,adjustVelocity(before,w.deltaY>0?1:-1)});
                return;
            }
        }
        if(keys.contains(p))zoomPitch(zoom,p.y);
        else if(ruler.contains(p)||e.mods.isCtrlDown()||(roll.contains(p)&&tuning.wheel==1&&!e.mods.isShiftDown()))zoomTime(zoom,p.x);
        else if(lane.contains(p)||e.mods.isShiftDown()){left-=(w.deltaY+w.deltaX)*400;scrolled();}
        else{top-=w.deltaY*320;left-=w.deltaX*400;scrolled();}
    }

    // What the mouse is on, or what it is changing right now.
    std::optional<Note> focusNote()const{
        if(drag!=Drag::none&&!draft.after.empty()){
            for(auto& n:draft.after)if(n.id==clicked.note.id||drag==Drag::draw)return n;
            return draft.after.front();
        }
        if(hover.note.id)for(auto& n:doc.notes())if(n.id==hover.note.id)return n;
        if(selection.size()==1)for(auto& n:doc.notes())if(n.id==*selection.begin())return n;
        return {};
    }

    // ---- painting ---------------------------------------------------------------------------
    void resized()override{
        auto r=getLocalBounds();
        const double middle=roll.isEmpty()?0:(top+roll.getHeight()/2.);
        const bool first=roll.isEmpty();
        auto side=r.removeFromRight(bar);
        auto base=r.removeFromBottom(bar);
        ruler=r.removeFromTop(rulerHeight);ruler.removeFromLeft(keysWidth);
        lane=r.removeFromBottom(velocity.active()?0:std::min(tuning.velocityHeight,r.getHeight()*3/10));lane.removeFromLeft(keysWidth);
        r.removeFromBottom(4);
        keys=r.removeFromLeft(keysWidth);roll=r;
        down.setBounds(side.withTop(roll.getY()).withBottom(roll.getBottom()));
        across.setBounds(base.withTrimmedLeft(keysWidth));
        if(!first&&!keepRows)top=middle-roll.getHeight()/2.;
        scrolled();
    }
    void paint(Graphics& g)override{
        g.fillAll(colour::ink);
        {Graphics::ScopedSaveState s(g);g.reduceClipRegion(roll);paintRows(g);paintNotes(g);
            if(drag==Drag::marquee){
                g.setColour(colour::mint.withAlpha(.15f));g.fillRect(marquee);
                g.setColour(colour::mint);g.drawRect(marquee,1.5f);
            }}
        {Graphics::ScopedSaveState s(g);g.reduceClipRegion(keys);paintKeys(g);}
        {Graphics::ScopedSaveState s(g);g.reduceClipRegion(ruler);paintRuler(g);}
        if(!velocity.active())paintLane(g);
        if(getStart){
            const int start=getStart();
            if(start>=0&&start*trackerRow<doc.length()){
                Graphics::ScopedSaveState clip(g);
                g.reduceClipRegion(roll);
                g.setColour(Colour(0xff83ddbb).withAlpha(.55f));
                g.drawVerticalLine(roundToInt(xOf(start*trackerRow)),float(roll.getY()),float(roll.getBottom()));
            }
        }
        paintPlayhead(g);
    }
private:
    std::optional<double> playhead;
    bool follow=true;
    std::optional<int> sounding;
    bool hushed=false;                      // interrupted: silent until the next press
    std::uint64_t grabbed=0;

    // Tells when this view or anything around it is hidden or taken off the screen.
    struct Watcher final:ComponentMovementWatcher {
        RollView& view;
        explicit Watcher(RollView& v):ComponentMovementWatcher(&v),view(v){}
        void componentMovedOrResized(bool,bool)override{}
        void componentPeerChanged()override{view.cancel();}
        void componentVisibilityChanged()override{if(!view.isShowing())view.cancel();}
        using ComponentMovementWatcher::componentMovedOrResized;
        using ComponentMovementWatcher::componentVisibilityChanged;
    };
    Watcher watcher{*this};
    void globalFocusChanged(Component* now)override{if(now!=this)hushPreview();}

    void preview(const Note& n){
        if(hushed||sounding==n.pitch)return;
        stopPreview();
        sounding=n.pitch;repaint(keys);
        if(onPreviewStart)onPreviewStart(n.pitch,n.velocity,n.instrument);
    }
    void stopPreview(){
        if(!sounding)return;
        sounding.reset();repaint(keys);
        if(onPreviewStop)onPreviewStop();
    }
    void hushPreview(){if(sounding){hushed=true;stopPreview();}}
    void previewKey(){
        Note n;n.velocity=drawnVelocity;
        n.pitch=pitchAt(jlimit(float(keys.getY()),float(keys.getBottom()-1),now.y));
        preview(n);
    }

    void repaintPlayhead(){
        if(playhead)repaint(juce::Rectangle<int>(roundToInt(xOf(*playhead))-8,ruler.getY(),17,lane.getBottom()-ruler.getY()));
    }
    // True if the view moved. Never moves under the user's hand.
    bool followPlayhead(){
        if(!follow||!playhead||roll.isEmpty()||drag!=Drag::none||across.isMouseButtonDown(true)||down.isMouseButtonDown(true))return false;
        const double x=xOf(*playhead),old=left;
        if(tuning.followMode==1)left+=x-roll.getCentreX();
        else if(x<roll.getX()||x>=roll.getRight()-12)left+=x-roll.getX()-24;
        else return false;
        scrolled();
        return left!=old;
    }
    void paintPlayhead(Graphics& g)const{
        if(!playhead)return;
        const float x=float(xOf(*playhead));
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(ruler.withBottom(lane.getBottom()));
        const float y=float(ruler.getY()),h=float(lane.getBottom()-ruler.getY());
        g.setColour(colour::ink.withAlpha(.6f));g.fillRect(x-2,y,4.f,h);
        g.setColour(colour::paper);g.fillRect(x-1,y,2.f,h);
        Path mark;mark.addTriangle(x-7,y,x+7,y,x,y+10);g.fillPath(mark);
    }

    Point<float> from,last,now;
    double fromTime=0,fromLeft=0,fromTop=0,fromBeat=0;
    int fromPitch=0,drawnLength=0,drawnVelocity=100;
    bool crossed=false;
    Hit clicked,hover;
    Drag pending=Drag::none;                // what "wait" becomes when the mouse really moves
    Notes origin;
    juce::Rectangle<float> marquee;
    std::set<std::uint64_t> marqueeBase;
    bool velocityTogether=false;

    void changed(){repaint();if(onChange)onChange();}
    void message(const char* s){if(onMessage)onMessage(tr(s));}
    void commit(const Edit& e){
        if(e.empty())return;
        doc.apply(e);prune();changed();
    }
    void commitCopy(Notes copies){
        for(auto& n:copies)n.id=doc.nextId();
        doc.apply({"Kopio",{},copies});
        selection.clear();for(auto& n:copies)selection.insert(n.id);
        changed();
    }
    void prune(){
        std::set<std::uint64_t> alive;
        for(auto& n:doc.notes())if(selection.count(n.id))alive.insert(n.id);
        selection=std::move(alive);
    }
    void selectChanged(){prune();hover={};changed();}

    void startNotes(bool shift){
        clicked=hitAt(from);
        if(velocity.active()&&clicked){
            const auto id=clicked.note.id;
            if(shift&&selection.erase(id))return;
            if(!shift&&!selection.count(id))selection.clear();
            selection.insert(id);
            origin=selected();
            draft.before=draft.after=origin;
            drag=Drag::velocity;
            return;
        }
        if(!velocity.active()&&tool==Tool::erase){drag=Drag::erase;eraseAlong(from,from);return;}
        if(!velocity.active()&&tool==Tool::draw&&(!clicked||tuning.drawOnNote==1)){startDraw();return;}
        if(!clicked){
            marqueeBase=shift?selection:std::set<std::uint64_t>{};
            selection=marqueeBase;marquee={from,from};drag=Drag::marquee;return;
        }
        const auto id=clicked.note.id;
        grabbed=id;
        if(shift){
            if(selection.erase(id)){drag=Drag::none;return;}
            selection.insert(id);
        }else if(!selection.count(id))selection={id};
        origin=selected();
        pending=tool==Tool::copy?Drag::copy:clicked.zone==Zone::left?Drag::left:
            clicked.zone==Zone::right?Drag::right:Drag::move;
        if(pending!=Drag::copy)draft.before=draft.after=origin;
        drag=Drag::wait;
        if(tuning.tapPreview==1&&(pending==Drag::move||pending==Drag::copy))preview(clicked.note);
        if(shift)clicked={};
    }
    void startDraw(){
        const int t=roundToInt(std::floor(fromTime));
        if(t<0||t>=doc.length()){drag=Drag::none;return;}
        Note n;
        n.id=doc.nextId();n.start=std::max(0,floorTo(t,grid));n.pitch=fromPitch;n.velocity=drawnVelocity;
        n.length=tuning.drawLength==1&&drawnLength>0?drawnLength:grid>1?grid:trackerRow;
        draft={"Piirto",{},{n}};selection={n.id};drag=Drag::draw;
        preview(n);
    }
    void dragDraw(){
        auto& n=draft.after[0];
        const int end=roundTo(roundToInt(timeAt(now.x)),grid);
        n.length=std::max(grid>1?grid:shortestFree,end-n.start);
    }
    static constexpr int shortestFree=30;
    void dragEdge(int raw){
        const bool atLeft=drag==Drag::left;
        const int edge=atLeft?clicked.note.start:clicked.note.end();
        const int dt=tuning.resizeSnap==1?roundTo(raw,grid):roundTo(edge+raw,grid)-edge;
        draft.after=resizeNotes(origin,dt,atLeft,grid>1?grid:shortestFree);
    }
    void dragMarquee(){
        const float x=float(xOf(fromTime)),y=float(from.y+fromTop-top);
        marquee=juce::Rectangle<float>(Point<float>(x,y),now);
        selection=marqueeBase;
        for(auto& n:doc.notes())if(noteBounds(n).intersects(marquee))selection.insert(n.id);
    }
    void eraseAlong(Point<float> a,Point<float> b){
        const int steps=1+int(a.getDistanceFrom(b)/4);
        for(int i=0;i<=steps;++i){
            const auto p=a+(b-a)*(float(i)/float(steps));
            if(!roll.toFloat().contains(p))continue;
            for(auto& n:doc.notes()){
                const bool gone=std::any_of(draft.before.begin(),draft.before.end(),[&](const Note& d){return d.id==n.id;});
                if(!gone&&noteBounds(n).contains(p))draft.before.push_back(n);
            }
        }
    }
    std::optional<Bar> barAt(float x)const{
        std::optional<Bar> best;
        float nearest=barStep;
        for(auto& b:bars()){
            const float d=std::abs(b.area.getCentreX()-x);
            // On equal places a selected note wins.
            if(d<nearest||(d==nearest&&selection.count(b.note.id))){nearest=d;best=b;}
        }
        return best;
    }
    int velocityAt(float y)const{return jlimit(1,127,roundToInt((lane.getBottom()-y)*127.f/float(lane.getHeight()-8)));}
    void startVelocity(){
        drag=Drag::velocity;velocityTogether=false;
        const auto b=barAt(from.x);
        if(b){
            clicked={b->note,Zone::body};
            velocityTogether=tuning.velocityGroup==1&&selection.size()>1&&selection.count(b->note.id);
        }
        if(velocityTogether){origin=selected();draft.before=draft.after=origin;}
        else paintVelocity(from,from);
    }
    void dragVelocity(){
        if(velocity.active()){
            draft.after=adjustVelocity(origin,roundToInt(from.y-now.y));
            return;
        }
        if(!velocityTogether){paintVelocity(last,now);return;}
        const int by=velocityAt(now.y)-velocityAt(from.y);
        draft.after=origin;
        for(auto& n:draft.after)n.velocity=jlimit(1,127,n.velocity+by);
    }
    void paintVelocity(Point<float> a,Point<float> b){
        const float low=std::min(a.x,b.x)-barStep/2.f,high=std::max(a.x,b.x)+barStep/2.f;
        for(auto& hit:bars()){
            const float x=hit.area.getCentreX();
            if(x<low||x>=high)continue;
            const float at=std::abs(b.x-a.x)<1?1.f:jlimit(0.f,1.f,(x-a.x)/(b.x-a.x));
            auto n=hit.note;n.velocity=velocityAt(a.y+(b.y-a.y)*at);
            auto old=std::find_if(draft.after.begin(),draft.after.end(),[&](const Note& d){return d.id==n.id;});
            if(old!=draft.after.end())*old=n;
            else{
                for(auto& original:doc.notes())if(original.id==n.id)draft.before.push_back(original);
                draft.after.push_back(n);
            }
        }
    }

    void autoScroll(){
        const bool notes=drag==Drag::marquee||drag==Drag::move||drag==Drag::copy||drag==Drag::left
            ||drag==Drag::right||drag==Drag::draw;
        if(!notes)return;
        beginDragAutoRepeat(30);
        auto outside=[](float v,int a,int b){return v<a?std::max(-60.f,v-a)*.25f:v>b?std::min(60.f,v-b)*.25f:0.f;};
        const float dx=outside(now.x,roll.getX(),roll.getRight()),dy=outside(now.y,roll.getY(),roll.getBottom());
        if(dx!=0||dy!=0){left+=dx;top+=dy;scrolled();}
    }
    void reveal(){
        const auto notes=selected();
        if(notes.empty())return;
        int a=notes[0].start,b=notes[0].end();
        for(auto& n:notes){a=std::min(a,n.start);b=std::max(b,n.end());}
        if(xOf(b)>roll.getRight())left+=xOf(b)-roll.getRight()+30;
        if(xOf(a)<roll.getX())left-=roll.getX()-xOf(a)+30;
        scrolled();
    }
    void scrolled(){
        if(roll.isEmpty())return;
        int end=doc.length();
        for(auto& n:doc.notes())end=std::max(end,n.end());
        const double width=std::max<double>(roll.getWidth(),(end+beat)*beatWidth/beat),height=scale.rows*rowHeight;
        left=jlimit(0.,width-roll.getWidth(),left);
        top=jlimit(0.,std::max(0.,height-roll.getHeight()),top);
        across.setRangeLimits(0,width,dontSendNotification);
        across.setCurrentRange(left,roll.getWidth(),dontSendNotification);
        down.setRangeLimits(0,height,dontSendNotification);
        down.setCurrentRange(top,roll.getHeight(),dontSendNotification);
        changed();
    }
    void scrollBarMoved(ScrollBar* b,double start)override{(b==&across?left:top)=start;changed();}

    // Vertical lines, thinned out when they would be closer than 7 px.
    template<class F> void lines(F draw)const{
        const double pulse=beatWidth/beat;
        const auto meter=doc.meter();
        const int bar=meter.bar()*trackerRow;
        const int step=grid>1&&grid*pulse>=7?grid:beat*pulse>=7?beat:bar;
        const int until=std::min(doc.length(),int(timeAt(roll.getRight()))+1);
        const int from=int(timeAt(roll.getX()));
        if(step<beat)for(int t=std::max(0,floorTo(from,step));t<=until;t+=step)
            if(t%trackerRow||meter.at(t/trackerRow)==Meter::Row::plain)draw(t,colour::line);
        for(int start=std::max(0,floorTo(from,bar));start<=until;start+=bar){
            draw(start,colour::barLine);
            if(step>beat)continue;
            int t=start;
            for(int n:meter.beats()){
                if(t!=start&&t<=until)draw(t,colour::beatLine);
                t+=n*trackerRow;
            }
        }
    }
    void paintRows(Graphics& g)const{
        for(int p=pitchAt(roll.getBottom());p<=pitchAt(roll.getY());++p){
            const float y=float(yOf(p));
            g.setColour(scale.isDark(p)?colour::rowDark:colour::rowLight);
            g.fillRect(float(roll.getX()),y,float(roll.getWidth()),float(rowHeight));
            g.setColour(scale.isRoot(p)?colour::beatLine:colour::ink.withAlpha(.5f));
            g.fillRect(float(roll.getX()),y+float(rowHeight)-1,float(roll.getWidth()),1.f);
        }
        lines([&](int t,Colour c){g.setColour(c);g.fillRect(float(xOf(t)),float(roll.getY()),1.f,float(roll.getHeight()));});
        const float end=float(xOf(doc.length()));
        g.setColour(colour::ink.withAlpha(.72f));
        g.fillRect(juce::Rectangle<float>::leftTopRightBottom(std::max(end,float(roll.getX())),float(roll.getY()),
            std::max(end,float(roll.getRight())),float(roll.getBottom())));
    }
    void paintNote(Graphics& g,const Note& n,bool chosen)const{
        const auto r=noteBounds(n).reduced(0,1).withTrimmedRight(1);
        if(!r.intersects(roll.toFloat()))return;
        if(velocity.active()){
            const auto tint=chosen?colour::amber:colour::mint;
            g.setColour(colour::button);g.fillRect(r);
            g.setColour(tint);
            g.fillRect(r.withWidth(r.getWidth()*n.velocity/127.f));
            g.drawRect(r,1.f);
            auto label=r.getIntersection(roll.toFloat());
            if(label.getWidth()>=25&&label.getHeight()>=12){
                g.setFont(FontOptions(std::min(14.f,label.getHeight()),Font::bold));
                auto text=label.withSizeKeepingCentre(24.f,label.getHeight());
                g.setColour(colour::ink.withAlpha(.86f));g.fillRoundedRectangle(text,2.f);
                g.setColour(colour::paper);g.drawText(String(n.velocity),text,Justification::centred,false);
            }
            return;
        }
        const float strength=.45f+.55f*n.velocity/127.f;
        g.setColour((chosen?colour::amber:colour::mint).interpolatedWith(colour::ink,1-strength));
        g.fillRoundedRectangle(r,2.5f);
        g.setColour(chosen?colour::paper:colour::ink);
        g.drawRoundedRectangle(r.reduced(.75f),2.5f,chosen?2.f:1.f);
        if(tuning.noteNames&&rowHeight>=17&&r.getWidth()>=38){
            g.setColour(colour::ink);g.setFont(FontOptions(14.f,Font::bold));
            g.drawText(String(scale.name(n.pitch)),r.withTrimmedLeft(8),Justification::centredLeft,false);
        }
    }
    void paintNotes(Graphics& g)const{
        const auto notes=visibleNotes();
        if(drag==Drag::copy&&!draft.after.empty()){
            for(auto& n:doc.notes())paintNote(g,n,false);
            for(auto& n:draft.after)paintNote(g,n,true);
            return;
        }
        for(bool chosen:{false,true})
            for(auto& n:notes)if((selection.count(n.id)>0)==chosen)paintNote(g,n,chosen);
    }
    void paintKeys(Graphics& g)const{
        for(int p=pitchAt(roll.getBottom());p<=pitchAt(roll.getY());++p){
            const auto r=juce::Rectangle<float>(float(keys.getX()),float(yOf(p)),float(keys.getWidth()-2),float(rowHeight));
            const bool here=sounding?*sounding==p:hover.zone!=Zone::none&&hover.note.pitch==p;
            g.setColour(here?colour::mint:scale.isDark(p)?colour::ink:colour::button);
            g.fillRect(r.withTrimmedBottom(1));
            if(rowHeight<14&&!scale.isRoot(p))continue;
            g.setColour(here?colour::ink:scale.isRoot(p)?colour::paper:colour::muted);
            g.setFont(FontOptions(rowHeight<14?12.f:15.f,scale.isRoot(p)?Font::bold:Font::plain));
            g.drawText(String(scale.name(p)),r.withSizeKeepingCentre(r.getWidth(),std::max(14.f,float(rowHeight))),Justification::centred,false);
        }
    }
    void paintRuler(Graphics& g)const{
        g.setColour(colour::panel);g.fillRect(ruler);
        g.setFont(FontOptions(15.f,Font::bold));
        const auto meter=doc.meter();
        const bool beats=beatWidth*meter.shortest()*trackerRow/beat>=56;
        auto mark=[&](int t,bool first,const String& text){
            const float x=float(xOf(t));
            if(x>ruler.getRight()||x<ruler.getX()-60)return;
            g.setColour(first?colour::barLine:colour::beatLine);
            g.fillRect(x,float(ruler.getY()+(first?0:14)),1.f,float(ruler.getHeight()));
            g.setColour(first?colour::paper:colour::muted);
            g.drawText(text,juce::Rectangle<float>(x+6,float(ruler.getY()),54,float(ruler.getHeight())),Justification::centredLeft,false);
        };
        for(int t=0,bar=1;t<doc.length();++bar){
            int count=1;
            for(int n:meter.beats()){
                if(t<doc.length()&&(beats||count==1))mark(t,count==1,String(bar)+(count==1?String():"."+String(count)));
                t+=n*trackerRow;++count;
            }
        }
        const int start=getStart?getStart():-1;
        if(start>=0&&start*trackerRow<doc.length()){
            const float x=float(xOf(start*trackerRow)),y=float(ruler.getY());
            g.setColour(Colour(0xff83ddbb));
            g.fillRect(x,y,2.f,float(ruler.getHeight()));
            Path flag;flag.addTriangle(x,y,x+12,y,x,y+10);g.fillPath(flag);
        }
    }
    void paintLane(Graphics& g)const{
        g.setColour(colour::panel);g.fillRect(lane.withLeft(0).withWidth(keysWidth-2));
        g.setColour(colour::muted);g.setFont(FontOptions(15.f,Font::bold));
        g.drawText("VOIMA",lane.withLeft(0).withWidth(keysWidth-2).withHeight(26),Justification::centred,false);
        if(const auto n=focusNote()){
            g.setColour(colour::paper);g.setFont(FontOptions(20.f,Font::bold));
            g.drawText(String(n->velocity),lane.withLeft(0).withWidth(keysWidth-2).withTrimmedTop(26).withHeight(26),Justification::centred,false);
        }
        Graphics::ScopedSaveState s(g);g.reduceClipRegion(lane);
        g.setColour(colour::rowDark);g.fillRect(lane);
        lines([&](int t,Colour c){g.setColour(c.withMultipliedAlpha(.6f));g.fillRect(float(xOf(t)),float(lane.getY()),1.f,float(lane.getHeight()));});
        for(auto& b:bars()){
            const bool chosen=selection.count(b.note.id)>0;
            g.setColour(chosen?colour::amber:colour::mint.withMultipliedBrightness(.8f));
            g.fillRect(b.area);
            g.setColour(colour::paper);g.fillRect(b.area.withHeight(2));
        }
    }
};
}
