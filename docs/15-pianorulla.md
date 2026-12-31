# Loimi 0.8.1 · Sama kuvio kahdessa editorissa

## Toiston aloituskohta

Napsauta pianorullan yläreunan tahtiviivainta numeroiden 1, 1.2, 1.3 kohdalla. Vihreä viiva näyttää aloitusmerkin trackerin rivin tarkkuudella. Pysäytettynä F7 aloittaa merkistä. Toiston aikana napsautus siirtää soiton suoraan valittuun kohtaan. Koko kuvion kierto säilyy. Kun kierrät merkistä loppuun, myös kierron alku siirtyy. Äänityksen aikana soitto ei hyppää. Viivaimen vetäminen vierittää tai zoomaa.

## Kokeile ensin

1. Avaa Muuntaja ensimmäiselle raidalle. Valitse Alt+4 ja kirjoita B Q E Q. Aloita kierto F6:lla.
2. Avaa **F3 Rulla**. Neljä nuottia näkyvät pianorullassa. Kokeile vasemman reunan koskettimia. Pysäytä halutessasi F8:lla.
3. Valitse oikealla hiirenpainikkeella kynä. Piirrä sointu. Venytä yhtä ääntä nuotin reunasta ja säädä voimakkuutta alakaistalla.
4. Valitse **Vapaa** ja siirrä nuotti lähelle toista riviä. Kun osoitin on nuotin päällä, alareuna näyttää alun, keston ja sijainnin trackerissa.
5. Palaa **F2**-painikkeella trackeriin. Valitse sama solu ja paina Insert. F3:ssa alun pitäisi olla 240 pulssia myöhemmin. Kesto ja voimakkuus säilyvät, ellei nuotti osu katkaisuun tai kierron rajaan.
6. Tallenna ensimmäinen kokeilu uudella nimellä Ctrl+Shift+S. Avaa tiedosto uudestaan ja kokeile myös WAV-vientiä.

## Voimakkuus suoraan nuoteista

Pidä **V** pohjassa väliaikaista säätöä varten. Napauta V:tä lyhyesti tai valitse **Vel [V]**, jos haluat jäädä tilaan. Palaa tavalliseen näkymään napauttamalla uudelleen tai painamalla Esc. Trackerin nuottinäppäimet toimivat kuten ennenkin.

Alakaista väistyy. Täyttö näyttää voimakkuuden ja riittävän leveissä nuoteissa näkyy myös arvo 1–127. Lyhyen nuotin tarkan arvon näet tilariviltä. Vedä nuottia ylös tai alas tai hienosäädä rullalla yksi yksikkö kerrallaan. Myös nuotin reunasta vetäminen säätää tässä tilassa vain voimakkuutta.

Valitse ryhmä kehyksellä tai Shift-napsautuksilla. Jokainen valittu nuotti muuttuu saman verran omasta lähtöarvostaan asteikon rajoissa. Esc kesken vedon peruu vedon. Ctrl+Z kumoaa valmiin vedon yhdellä kertaa.

[Myöhemmin kokeiltavia ideoita](22-voimakkuusideat.md)

## Hiiri

| Toiminto | Ele |
| --- | --- |
| Työkalut | Avaa paletti oikealla painikkeella. Valitse napauttamalla tai vetämällä ja vapauttamalla. |
| Valinta | Napsauta nuottia tai vedä kehys. Keskeltä vetäminen siirtää, reunasta vetäminen muuttaa kestoa. |
| Kynä | Piirrä vasemmalla painikkeella haluamasi kesto. |
| Kopio | Vedä nuotti tai ryhmä toiseen paikkaan. Monista tekee kopion seuraavan kokonaisen neljäsosaetäisyyden päähän. |
| Kumi | Pyyhkäise poistettavien nuottien yli. Yksi veto on yksi kumottava muutos. |
| Voimakkuus | Vedä alakaistan pylvästä pystysuunnassa. Päällekkäisten sävelten pylväät ovat vierekkäin. |
| Näkymä | Siirrä keskimmäisellä painikkeella. Zoomaa aikaviivaimen tai koskettimien päällä rullalla. Sovita näyttää koko kuvion. |

Jos olet tallentanut erillisen prototyypin asetukset tiedostoon `%APPDATA%\\Loimi\\pianorulla.json`, Loimi lukee ne avatessaan pianorullan. Eleet voivat silloin poiketa oletuksista.

## Kuviot ja toisto

Pianorulla näyttää valitun raidan kuvion yhden kierroksen. Jos sama kuvio on linkitetty useaan osaan, muutos kuuluu niissä kaikissa. Tee ensin trackerissa Ctrl+Shift+D, jos haluat muokata vain yhden osan versiota.

F6 kierrättää osaa, F5 käynnistää kappaleen alusta ja F8 pysäyttää. Pianorulla pitää muokattavan kuvion paikallaan osan vaihtuessa. Soittoviiva näkyy, kun kyseinen kuvio soi. **Seuranta** määrää vieriikö näkymä viivan mukana. Soitinta tai mikseriä voi säätää omassa ikkunassaan.

Pianorullan kumoa ja tee uudelleen koskevat tällä avauskerralla tehtyjä muutoksia. Trackerin Ctrl+Z ulottuu myös sitä aiempiin muutoksiin. Pelkkä F2/F3 ei muuta nuotteja.

## Mitä trackerissa näkyy

Yksi neljäsosa on 960 pulssia ja trackerin rivi 240. Esimerkiksi alku 257 näkyy rivillä 001 viiveellä +17. Tarkan keston ja MIDI-voimakkuuden näkee alareunasta valitsemalla solun. Trackerissa syötetyn nuotin kesto seuraa tavallisesti sarakkeen seuraavaa merkintää. Pianorullassa piirretyllä nuotilla on oma kesto.

- Tilde nuotin vieressä kertoo viiveestä. +2 tarkoittaa kahta lisänuottia näkyvän nuotin lisäksi. Lisänuottien määrä näkyy viivemerkin sijasta.
- Piste tyhjentää nuottisolun kaikkine sävelineen. Myös uuden nuotin kirjoittaminen korvaa koko solun. Kopiointi, rivinsiirto ja transponointi koskevat koko solua. Voimakkuussarakkeen muokkaus koskee näkyvää säveltä. Muokkaa yksittäisiä sointuääniä pianorullassa.
- OFF ja CUT katkaisevat sarakkeensa äänet. Kuviota pidempi kesto säilyy tiedostossa mutta toisto päättyy kierron tai osan reunalla. Saman sävelen päällekkäisten äänten käyttäytyminen riippuu myös soittimesta.
- Aiemmat L1–L3-projektit aukeavat. Loimi 0.4 kirjoittaa L4-muotoa, jota aiemmat versiot eivät avaa.

## Toteutus

Pianorullakomponentti on kopio loimi-repon [prototyypin versiosta 6fb6238](https://github.com/s2000591/loimi/tree/6fb6238dca8d49248d3057ea39c8d7000c0aaea9/prototypes/pianorulla/Source). Sen kuusi otsikkotiedostoa ovat hakemistossa Source/Roll. RollDocument sovittaa komponentin Gridin muutoshistoriaan. Nuottien tunnisteet ovat paikallisia muokkausistunnolle. Tallennus ja toisto käyttävät kuvion omia soluja. Muutokset prototyyppihaarassa eivät päivity automaattisesti pääohjelmaan.
