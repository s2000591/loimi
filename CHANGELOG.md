# Loimen muutosloki

Uusin versio on ylimpänä. Vanhemmista versioista on koottu tärkeimmät muutokset käyttöohjeista ja README-tiedostosta.

## Seuraava versio

- Osalla on tahtilaji. Napsauta trackerin Rivit-kentän keskeltä, valitse osavalikosta Tahtilaji tai hae Ctrl+K:lla. Valmiina ovat 4/4, 2/4, 3/4, 5/4, 6/8, 7/8, 9/8, 12/8 ja bulería. Oma jako kirjoitetaan riveinä, esimerkiksi 4+4+6. Valinnan voi asettaa kerralla kaikkiin osiin ja kumota Ctrl+Z:lla.
- Trackerin korostukset, pianorullan viivat ja asteikko sekä sovituksen tahtinumerot seuraavat osan tahtilajia. Nuotit ja osan pituus eivät muutu.
- Sovituksessa jokainen osa alkaa uudesta tahdista. Numerot muuttuvat 4/4-kappaleissa vain, jos jonkin osan pituus ei ole 16:lla jaollinen.
- PgUp ja PgDn siirtyvät trackerissa yhden tahdin. Alt+D valitsee iskun ja jokainen uusi painallus seuraavan. 4/4:ssä ne ovat yhä 16 ja 4 riviä.
- Shift ja Rivit-kentän − tai + muuttavat osan pituuden seuraavaan täyteen tahtiin. Aiemmin askel oli neljä riviä.
- Alarivillä näkyvät kursorin tahti ja isku, esimerkiksi 2.3. Saman rivin vihje vaihtuu sen mukaan, onko kursori nuotissa, VOL-kentässä vai onko blokki valittuna.
- Tallentamattoman projektin nimi on Uusi kappale, ja tallennus ehdottaa nimeä Kappale.
- **Yhteensopivuus:** projekti tallentuu L9-muodossa vain, jos jossakin osassa on muu kuin 4/4. Vanhempi Loimi ei avaa L9-tiedostoa. Kaikki vanhat projektit avautuvat.
- Sovituksen MIDI-kuvion ja raidan nimen pikavalikossa on nyt **Avaa pianorullassa** (F3).

- Sovituksen painikkeiden työkaluvihjeet kertovat toiminnon kohteen ja pikanäppäimen. Myös mikserin efektiriveillä on vihjeet.

- Sovituksen kuvioissa näkyvät tunnistetut soinnut ja käytetyt sävelet transponoinnin jälkeen. Valitun osan sävelet näkyvät myös raitanimen alla. Rummuiksi merkityillä raidoilla sävelnimet jäävät pois.

- Mikserin kanavat, bussit ja master näyttävät efektit allekkain käsittelyjärjestyksessä. Jokaisella rivillä on Avaa, ohitus, siirtonuolet ja poisto. Nuolilla tehdyn siirron voi kumota. Oletusikkunassa näkyy kuusi efektiä, pidemmät ketjut voi vierittää.

- Pianorullan tahtiviivaimen napsautus siirtää myös käynnissä olevan toiston valittuun kohtaan. Vihreä viiva näyttää aloitusmerkin nuottialueella.
- Trackerin Shift+Delete ei enää siirrä soluja eikä tyhjennä blokkia. Shift+Insert toimii kuten ennen.
- Trackerin Backspace tyhjentää edellisen rivin kentän samasta sarakkeesta ja siirtyy siihen. VOL-kentässä se palauttaa voimakkuudeksi 48. Ensimmäisellä rivillä se ei tee mitään.
- Numeronäppäimistön / laskee oktaavia myös silloin, kun Windows antaa sille miinuksen näppäinkoodin. Shift+7 toimii edelleen.
- Piste tyhjentää kursorin nuottisolun myös vanhan blokkivalinnan aikana. VOL-kentässä piste palauttaa arvon 48. Delete tyhjentää blokin vain kursorin ollessa sen sisällä.
- Soittimen esikuuntelu alustetaan jo ladatessa myös ilman MIDI-tuloa. Toistoa ei tarvitse ensin käynnistää F6:lla.
- Trackerin vasemman reunan M-laskuri poistaa kaikki raitamykistykset ja S-laskuri kaikki raitasoolot. Yksi kumous mikserissä palauttaa aiemmat valinnat.
- Trackerin raidan M-painike mykistää raidan tai palauttaa äänen siirtämättä kursoria. Ctrl+F10 tekee saman kursorin raidalle. Mykistyksen voi kumota mikserissä.
- Aktiivinen M näkyy punaisena ja S keltaisena. Raitaotsikon vasemmassa reunassa näkyvät mykistettyjen ja soolotettujen raitojen määrät.
- Joka neljännen rivin taustakorostus on hillitympi. Joka 16. rivin korostus säilyy ennallaan.

<!-- Lisää tulevat käyttäjälle näkyvät muutokset tähän. -->

## 0.16.0

- Muuttuneesta projektista syntyy kahden minuutin välein palautuskopio, kun toisto ja tallennus ovat pysähtyneet. Tiedostovalikossa on Avaa palautuskopio. Palautettu työ tallennetaan uudella nimellä.
- Ctrl+K → Diagnostiikka näyttää prosessin muistinkäytön, kahvat, kumoushistorian koon, MIDI-laskennan määrän ja palautuskopion polun.
- Trackerin kumous säilyttää 128 askelta vähemmällä muistilla. MIDI-laskenta käyttää muuttumattomien sijoitusten tapahtumia uudelleen. Projektimuoto ja pikanäppäimet säilyvät.

## 0.15.0

- Ctrl+I avaa pluginiselaimen soittimiin ja Ctrl+Shift+I efekteihin trackerissa ja sovituksessa. Otsikko näyttää kohderaidan.
- Lisää useita hakusanoja, rajaa valmistajalla ja käytä suosikki- ja viimeisimmät-painikkeita. Hakukentässä nuolet vaihtavat valintaa ja Enter lataa.
- Aiemmat tagit, suosikit ja projektimuoto säilyvät. Mikserin valitsimet näyttävät vain efektejä.

## 0.14.0

- Ctrl+L avaa trackerin osalistan. Ctrl+Enter lisää linkitetyn toiston, Ctrl+D itsenäisen kopion. Ctrl+P nimeää osan ja Ctrl+Shift+P raidan.

- Sovituksessa voi nimetä ja värittää osia ja raitoja, valita osavälin Shiftillä, kuunnella sitä F6:lla ja mykistää MIDI-kuvion M:llä.
- Kokonaisten osien mukana liikkuvat myös WAV-alueet ja automaatio. Ctrl+Z kumoaa rakenneoperaation.
- Ctrl+B avaa kappalekohtaisen kuviovaraston. Kuuntele kuvioita eri soittimilla, merkitse suosikit ja ota kopio käyttöön. Raidalla voi olla yli 64 kuviota.
- **Tallenna uudella nimellä.** Nimet, värit, suosikit, paikalliset mykistykset ja suuret varastot käyttävät L8-muotoa. Vanhat versiot eivät avaa sitä.

## 0.13.0

- Trackerin tavalliset rivit ovat hieman aiempaa tummemmat. Joka neljännen ja kuudennentoista rivin alkuperäiset korostusvärit on palautettu.
- **Ctrl+D kopioi osan itsenäisesti.** Kopion MIDI-kuvioiden muokkaus jättää alkuperäisen ennalleen. Valitse osavalikosta Lisää linkitetty toisto, jos haluat jakaa nuotit. Vanhojen projektien linkit säilyvät.
- Kuvion valinta varastosta ja Alt+vasen/oikea tuovat oman kopion. Ctrl+veto sovituksessa linkittää edelleen.
- **Ctrl+K** avaa komentohaun. Kirjoita esimerkiksi soolo tai Ctrl+D. Valitse nuolilla ja paina Enter tai napsauta tulosta. Esc sulkee haun.

## 0.12.1

- [Mikserin](docs/13-mikseri.md) kanavilla, busseilla ja masterilla on omat EQ- ja Comp-pikapaikat. Valitse efekti nuolesta ja avaa editori nimestä.
- Pikavalikko hyödyntää kirjaston tageja ja suosikkeja. Efektit voi ohittaa ja niiden järjestystä vaihtaa. Paikat tallentuvat projektin mukana.

## 0.12.0

- [Trackerissa](docs/09-tracker.md) muokkaus on oletuksena päällä ja toiston seuranta pois. Yläpalkin Ctrl+E ja Ctrl+F ohjaavat niitä erikseen. Rivien tausta on aiempaa tummempi.
- Blokki säilyy kursoria siirrettäessä. Alt+Q/A transponoi sitä myös toiston aikana. Shift mukana siirto on oktaavi. Esc tai Alt+U poistaa valinnan.
- Vaihda osaa miinuksella ja plussalla. Numeronäppäimistön miinus vaihtaa nyt osaa. Nuotin vapautus onnistuu edelleen näppäimillä `<` ja `§`.
- Shift+F10 tai raidan S-painike vaihtaa soolotilaa. Mikserissä E tai 1–9 avaa efektin hiiren alla olevalta kanavalta.
- [Sovituksessa](docs/19-sovitus.md) voi transponoida valitut MIDI-kuviot tai koko osan muuttamatta linkitettyjä toistoja. F1 avaa näkymäkohtaisen ohjeen trackerissa ja sovituksessa.
- **Yhteensopivuus.** Sovituksen transponointi tallentuu L7-muodossa. Vanhemmat versiot eivät avaa sitä. Säilytä alkuperäinen projekti tallentamalla eri nimellä.

## 0.11.0

- [Kumoa ja tee uudelleen](docs/22-kumoa.md) toimivat näkymäkohtaisesti. Tracker ja sovitus jakavat kuviohistorian. Mikserillä ja WAV-näkymällä on omat historiansa.

## 0.10.0

- [Pluginikirjasto](docs/21-pluginikirjasto.md) kokoaa VST3-soittimet ja efektit samaan hakuun. Voit merkitä suosikkeja ja lisätä omia tageja.

## 0.9.0

Loimi lisää [mikseriin](docs/13-mikseri.md) säätyvän koon, leveämmät liukusäätimet, VST3-efektihaun, ryhmäbussit ja VST3-soittimien erillislähdöt. Tallenna bussiprojekti uudella nimellä. Vanha versio ei avaa lisäkanavia.

## 0.8.1

Loimi tuo pianorullaan [V-tilan](docs/15-pianorulla.md). Säädä yksittäistä nuottia tai valintaa suoraan nuottien päältä vetämällä ja hiiren rullalla.

## 0.8.0

Loimi lisää koko näytön tilan (F11), Space-valikon, trackerin ja pianorullan yhteisen aloitusmerkin, soitinlistan (Ctrl+J), muokkauksen kytkimen (Ctrl+E) ja VST3-ikkunoiden sovituksen. [Kokeiluohje](docs/09-tracker.md)

## 0.7.5

Loimi tuo yhteisen toimintopalkin, tiiviimmän trackerin ja leveän mikserin. Avaa, uusi projekti, tallennus eri nimellä ja WAV-vienti löytyvät Projekti-valikosta. Osan numerosta pääsee osavalikkoon. Sovituksessa Ryhmä-valikon monivalinta ja kuvion oikea painike mahdollistavat hiirityöskentelyn. [Kokeilumuistio](Koemuistio.txt)
