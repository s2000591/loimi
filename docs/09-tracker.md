# Loimi 0.14.0 · Tracker

Käynnistä Loimi.exe. Lataa tuttu soitin raidan nimestä tai Ctrl+I:llä. Ctrl+Shift+I avaa [pluginiselaimen](21-pluginikirjasto.md) suoraan raidan efekteihin. Voit myös pudottaa luotetun .vst3-kansion suoraan raidalle. UI tai Enter avaa soittimen ikkunan. Klikkaa takaisin nuottiruutuun, kun haluat kirjoittaa.

## Koko kappale trackerissa

Avaa oikeaan reunaan **Osat** painamalla Ctrl+L. F5 soittaa listan alusta, F6 kierrättää nykyistä osaa ja F8 pysäyttää. Vihreä rivi kertoo mitä muokkaat ja keltainen viiva mitä kuulet.

1. Kirjoita ensimmäinen osa ja nimeä se Ctrl+P:llä. Ctrl+Shift+P nimeää raidan.
2. Tee Ctrl+Insertillä tyhjä seuraava osa tai Ctrl+D:llä itsenäinen kopio. Vaihda osaa miinuksella ja plussalla.
3. Tee rakenne A–B–A painamalla B:ssä Ctrl+Enter ja valitsemalla A. Myös Ctrl-napsautus A:n rivillä lisää sen nykyisen osan perään. Nuoli merkitsee aiemman osan kanssa yhteisiä MIDI-kuvioita. WAV-alueet ja automaatio kopioidaan erikseen.
4. Muokkaukset yhteisiin nuotteihin kuuluvat molemmissa A-osissa. Jos haluat viimeiseen A:han eri basson, paina sen bassoraidalla Ctrl+Shift+D ennen kirjoittamista. Voit myös kokeilla muuta kuviota [varastossa](29-kuviovarasto.md) painamalla Ctrl+B.
5. Siirrä osaa Ctrl+Shift+PageUp/PageDown. Ctrl+Delete poistaa osan ja Ctrl+Z kumoaa. Oikea hiiripainike avaa osan valikon.

Ctrl+G näyttää saman järjestyksen [sovituksessa](19-sovitus.md). Voit siirtää siellä useita osia kerralla ja palata Ctrl+G:llä jatkamaan trackerissa.

## Ensimmäinen kuvio

1. Valitse Muuntaja ensimmäiselle raidalle. Oletusoktaavi on 4. Keski-C näkyy muodossa C-5.
2. Paina Alt+4 ja sitten B Q E Q. Näet G-4, C-5, E-5 ja C-5 riveillä 000, 004, 008 ja 012.
3. Päätä viimeinen nuotti riville 016 näppäimellä 1. Kokeile F6 ja F8. Uusi nuotti päättää aiemman saman sarakkeen nuotin. Ilman lopetusta ääni jatkuu patternin loppuun.
4. Muuta pituutta Rivit-kentän painikkeilla tai hiiren rullalla. Shift ja painike siirtyvät seuraavaan täyteen tahtiin. Lyhennyksen piilottamat rivit säilyvät myös tiedostossa.
5. Vaihda tahtilaji napsauttamalla Rivit-kentän keskeltä. Valikossa näkyvät iskujen pituudet riveinä: 3/4 on 4+4+4, 7/8 on 4+4+6 ja bulería 6+6+4+4+4. Tahdin ensimmäinen rivi ja iskut korostuvat. Nuotit eivät siirry. Jos viimeinen tahti jää vajaaksi, alareuna kertoo sopivat osan pituudet.
6. Tallenna Ctrl+S:llä. Avaaminen onnistuu Ctrl+O:lla. Vie WAV pysäyttää toiston ja kirjoittaa patternin kahden sekunnin jälkisoinnilla Musiikki-kansion Loimi-alikansioon. Tiedostonimi näkyy alareunassa.

## Toisto ja syöttö

Space käynnistää oletuksena F6-kierron. Valitse yläpalkin Space-valikosta kierto alusta, kierto merkistä loppuun, toisto merkistä tai kappale alusta. Loimi muistaa valinnan. Kun merkkiä ei ole, Space käyttää alkua. F7 käyttää tällöin kursoria.

Napsauta rivinumeroa tai pianorullan yläasteikkoa. Vihreä merkki jää paikalleen, vaikka siirrät muokkauskursoria. Rivinumeron oikea painike poistaa merkin. Asteikon vetäminen vierittää ja zoomaa edelleen.

Yläpalkin vierekkäiset Seuraa- ja Edit-painikkeet näyttävät tilan ja pikanäppäimen. Oletuksena **Edit ON** ja **Seuraa pois**. Voit kirjoittaa nuotteja toiston aikana. Toistorivi korostuu erillään kursorista. Ctrl+F kytkee trackerin automaattisen vierityksen ja osan vaihdon sekä sovituksen vierityksen. Ctrl+E vaihtaa esikuunteluun (Edit OFF), jolloin näppäimistöllä voi kokeilla nuotteja kirjoittamatta niitä toiston aikana. MIDI-otto aloitetaan erikseen REC-painikkeella.

Avaa Soittimet (Ctrl+J). Valitse soitin klikkaamalla sen nimeä. Uusi nuotti saa valitun INS-numeron ja menee kursorin raidalle. Myös MIDI-otto käyttää valittua soitinta. Oman raidan soitin palauttaa raidan mukaisen syötön. Avaa-painike avaa soittimen ikkunan. Näkymä-valikosta voi valita automaattisen sovituksen tai 50–200 prosentin koon. Jos VST3 ei tue skaalausta, käytä vierityspalkkeja.

## Näppäimet

| Komento | Toiminta |
| --- | --- |
| F1 / F2 | Näppäinohje / näytä nuottikursori |
| F5 / F6 / Ctrl+F6 | Alusta kerran / kierto alusta / kierto kursorista |
| Ctrl+F7 / F7 / F8 | Merkitse rivi / soita merkistä tai kursorista / pysäytä |
| F9 / F10 / Shift+F11 / F12 | Audio, neljännes, puoliväli ja kolme neljännestä |
| F11 | Koko näyttö päälle tai pois |
| Space | Valittu toistotapa / seis |
| Ctrl+J / Ctrl+E | Soitinlista / trackerin muokkaus toiston aikana |
| Ctrl+F | Vieritys toiston mukana päälle tai pois |
| − / + | Edellinen / seuraava osa trackerissa ja sovituksessa, myös numeronäppäimistöllä. Ei luo uusia osia. |
| Ctrl+B | Avaa [kuviovarasto ja pikakuuntelu](29-kuviovarasto.md) |
| Ctrl+K | Komentohaku. Kirjoita nimi tai pikanäppäin, valitse nuolilla ja suorita Enterillä. |
| Ctrl+Insert / Ctrl+D | Lisää tyhjä osa / itsenäinen kopio nykyisen jälkeen |
| Raitaotsikon vasen reuna | Punainen M ja keltainen S näyttävät mykistettyjen ja soolotettujen raitojen lukumäärät myös silloin, kun raidat eivät näy. Napsauta M-laskuria poistaaksesi kaikki raitamykistykset tai S-laskuria poistaaksesi kaikki raitasoolot. Kumoa kerralla mikserissä (Ctrl+M, sitten Ctrl+Z). |
| Ctrl+F10 / raidan M | Mykistä raita tai palauta ääni. M ei siirrä kursoria. Ctrl+F10 koskee kursorin raitaa. Mykistys on yhteinen mikserin kanssa. |
| Shift+F10 / raidan S | Kytke soolo päälle tai pois. Näppäin koskee kursorin raitaa. S ei siirrä kursoria. Useita raitoja voi soolottaa yhdessä mikserin kanssa. |
| Nuolet, Tab, Shift+Tab | Kenttä kerrallaan, seuraava raita, edellinen raita |
| Home / End, PgUp / PgDn | Ensimmäinen / viimeinen rivi, yksi tahti ylös / alas |
| Z S X D C V G B H N J M | Alempi oktaavi puolisävelaskelittain |
| Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P | Ylempi koskettimisto |
| / ja * | Oktaavi alas / ylös, myös numeronäppäimistöllä. Suomalaisella näppäimistöllä / on Shift+7. Yläpalkin Okt-painikkeen vasen reuna laskee oktaavia. |
| Alt+1–9 / Alt+0 | Riviaskeleen pituus / seuraava nuottisarake samalla rivillä |
| Piste / Alt+R | Tyhjennä kursorin kenttä myös blokin ollessa valittuna / toista viimeinen syöte |
| 1 / § tai < | Katkaisu / nuotin vapautus |
| VOL ja kaksi numeroa | Voimakkuus 00–64. Piste palauttaa oletuksen 48. |
| Insert / Delete | Siirrä soluja alas / ylös aktiivisessa sarakkeessa. Shift+Insert siirtää soluja alas kaikissa sarakkeissa. Shift+Delete ei tee mitään. Delete blokin sisällä tyhjentää valinnan. |
| Shift+nuolet / hiiriveto | Suorakulmainen valinta |
| Alt+B / Alt+E | Merkitse valinnan alku ja loppu |
| Alt+D / Alt+L / Alt+U | Valitse isku, toistettuna yksi isku lisää / sarake, toistettuna koko patterni / poista valinta |
| Ctrl+A / Esc | Valitse kaikki / poista valinta |
| Ctrl+C / X / V | Kopioi / leikkaa / liitä kohdistimesta tai valinnan vasemmasta yläkulmasta |
| Ctrl+Shift+V | Liitä vain tyhjiin soluihin |
| Alt+C / Z / O / M | Kopioi / leikkaa / liitä korvaten / liitä tyhjiin |
| Alt+Q / Alt+A | Nosta / laske puolisävel. Shift mukana siirtää oktaavin. |
| Ctrl+Z / Ctrl+Y tai Ctrl+Shift+Z | Kumoa / tee uudelleen |
| Ctrl+N / O / S / Shift+Ctrl+S | Uusi / avaa / tallenna / tallenna nimellä |

## Mitä versioon kuuluu

Yksi 1–128 rivin patterni, neljä VST3-raitaa ja kaksi nuottisaraketta soitinta kohti. Rivijako on neljä riviä neljäsosassa. Molemmat sarakkeet käyttävät samaa MIDI-kanavaa. Kaksi samanaikaista samaa säveltä voi käyttäytyä eri tavoin eri soittimissa. Katkaisu ja vapautus säilyvät eri merkintöinä, mutta VST3 saa molemmista MIDI-nuotin lopun. Soittimen oma release voi siis jäädä kuuluviin.

Leikepöytä toimii Loimin sisällä myös projektista toiseen. Liittäminen rajautuu patterniin. Kumoushistoria koskee ruudukkoa, tempoa ja pituutta. Soittimen vaihtoa tai pluginin omia säätöjä ei voi kumota siinä. MIDI-koskettimisto on soittamista varten. Nuottien kirjoitus tapahtuu tietokoneen näppäimistöllä. VST3:t toimivat samassa prosessissa, joten tallenna ennen uuden soittimen testaamista. Puuttuva soitin estää projektin avaamisen tässä versiossa.

Vanha koepenkki käynnistyy komennolla `Loimi.exe --bench`. Sen .tracktionedit-tiedostot ovat erillisiä trackerin .loimi-projekteista.

## Blokin transponointi toiston aikana

Merkitse alku Alt+B:llä ja loppu Alt+E:llä tai valitse Shift+nuolilla. Tavallinen kursorin siirto, Tab ja nuottiruudun napsautus säilyttävät blokin rajat. Alt+Q nostaa ja Alt+A laskee blokin säveliä puolisävelaskeleen, Shift mukana oktaavin. Transponointi toimii myös toiston aikana Edit OFF -tilassa. Ilman blokkia vain kursorin solu muuttuu. Trackerissa muutos kuuluu saman kuvion kaikissa linkitetyissä toistoissa.

Esc tai Alt+U poistaa valinnan. Jos siirrät kursorin kopioinnin jälkeen, liittäminen alkaa kursorista. Blokin ulkopuolella Delete siirtää kursorin sarakkeen soluja ylöspäin. Backspace siirtyy yhden rivin ylöspäin ja tyhjentää siellä saman sarakkeen kentän. VOL-kentässä se palauttaa voimakkuuden arvoon 48. Ensimmäisellä rivillä se ei tee mitään. Piste ja Backspace eivät siirrä muita nuotteja.
