# MIDI-äänitys 0.6.0

1. Kytke koskettimisto ja lataa raidalle soitin. F2 näyttää trackerin. Avaa MIDI ja tarkista valintamerkki. Jos Launchkeylla on useita portteja, valitse koskettimien MIDI-portti. DAW-portti voi lähettää vain ohjausviestejä. Valinta on voimassa tämän istunnon ajan.
2. Kokeile soittaa. Valittu raita seuraa trackerin kursoria. Jos laite kytkettiin myöhemmin, valitse **Etsi laitteet uudelleen** ja avaa valikko uudelleen.
3. Valitse halutessasi harjoituskierros. Metronomi on oletuksena päällä oton ajan. Paina **REC** tai **Ctrl+R**. Keltainen palkki on harjoittelua, punainen tallentaa. Paina koskettimet uudestaan oton alussa.
4. Otto päättyy valitun raidan yhden kierron jälkeen. **F8** tai **Ctrl+R** lopettaa aiemmin ja säilyttää soitetun osuuden. **Esc** peruu. Pohjaan jääneet nuotit loppuvat oton rajalla.
5. Tarkista tulos F3:lla. **F2 → Ctrl+Z** kumoaa koko oton. Tallenna projekti Ctrl+S:llä.

## Mihin nuotit tulevat?

Soitto lisätään valitun kuvion aiempien nuottien päälle. Esimerkiksi 16 rivin rumpukuvio 64 rivin osassa ottaa vastaan 16 riviä soittoa. Sama otto kuuluu kaikissa linkitetyissä toistoissa. Tee ensin itsenäinen kopio, jos haluat vaihtelua vain yhteen osaan. Jos molemmissa sarakkeissa on katkaisu samalla rivillä, koko otto jää odottamaan. Siirrä katkaisu ja valitse MIDI-valikosta odottavan oton lisäys. Odottava otto on vain muistissa.

Kaikki valitun tulon sallitut kanavat päätyvät samalle raidalle. Sävel, aloitus, kesto ja voimakkuus säilyvät 960 pulssin tarkkuudella neljäsosaa kohden ilman ruudukkokvantisointia. Sustain (CC64) pidentää nuotteja. Alkuperäisiä kanavia, pedaaliviestejä, pitch bendiä tai muita ohjainkäyriä ei tallenneta. Äänilaitteen ja MIDI-ajurin viive voi vaikuttaa soittotuntumaan.

## Testaus

MidiTakeTest kattaa ajoituksen, soinnut, pedaalin, saman sävelen uudelleen painamisen, kierron rajat, linkitykset, projektimuodon ja kumoamisen. Windowsin editoritesti syöttää aikaleimatut tapahtumat puskuriin ja tarkistaa tallennetun projektin ja Muuntajan WAV-aloituksen. Fyysinen tulo, harjoituskierroksen vaihtuminen, viive ja kuuntelu testataan erikseen koskettimistolla.
