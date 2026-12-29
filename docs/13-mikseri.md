# Loimi 0.3.0 · Mikseri ja raidat

Avaa **Mikseri** tai paina trackerissa **Ctrl+M**. Ikkuna aukeaa valitun raidan kohdalta. Vasemman yläkulman nuolilla voi selata neljän raidan sivuja. Stereo-master pysyy oikeassa reunassa. Mikserissä toimivat F5–F8 ja Ctrl+S. Esc tai Ctrl+M sulkee mikseri-ikkunan. Mikserin voi siirtää toiseen näyttöön ja jättää auki soittimen oman ikkunan viereen.

## Ensimmäinen miksaus

1. Lataa soittimet trackerissa ja käynnistä kierto F6:lla.
2. Säädä kanavan vaakaliu'ulla panorointia ja pystyliu'ulla tasoa. Kaksoisnapsauta palauttaaksesi keskikohdan tai 0 dB. Mittarit näyttävät vasemman ja oikean kanavan huiput. Punainen tarkoittaa yli 0 dB:n tasoa.
3. **Mute** mykistää raidan. **Solo** jättää kuultaviin sooloon valitut raidat. Tarkista nämä ennen vientiä.
4. Pudota luotettu .vst3-efekti mikserikanavalle tai paina **+ VST3 FX**. Trackerin otsikkoon pudotetaan edelleen soitin.
5. Avaa efektipainikkeesta ketju. Valitse efektin nimen alta Avaa, Ohita, Siirrä ylemmäs, Siirrä alemmas tai Poista. Numerot ilmaisevat käsittelyjärjestyksen. Sama toimii masterissa.
6. Tallenna Ctrl+S:llä trackerissa. Vie WAV käyttää samaa miksausta. Kahden sekunnin jälkisointi voi leikata pitkän kaiun.

Signaali kulkee soittimesta raidan efektien kautta raidan voimakkuuteen ja panorointiin. Raidat summataan ennen master-efektejä ja masterin lopputason säätöä. Erillistä automaattista normalisointia tai limitteriä ei ole.

## Raitojen hallinta

**Raidat** tai **Ctrl+T** avaa raitaluettelon. Uusi projekti alkaa neljällä raidalla. Lisää raita luo loppuun uuden tyhjän raidan. Voit valita raidan nimestä tai siirtyä Tabilla ja Shift+Tabilla. Tracker näyttää niin monta raitaa kuin ikkunaan mahtuu luettavasti. Kullakin raidalla on kaksi nuottisaraketta ja oma kuviopankki.

Raitoja voi olla 1–32. Raidan poisto koskee kaikkia osia, soittimen asetuksia ja raidan efektejä. Poisto kysyy vahvistuksen. Sekä lisääminen että poistaminen pysäyttävät toiston ja tyhjentävät trackerin kumoamishistorian. Ctrl+Z koskee trackerimuokkauksia. Tee tarvittaessa ensin kopio Ctrl+Shift+S:llä.

Loimi avaa L1- ja L2-projektit. Versio 0.3.0 kirjoittaa L3-muotoa, jota vanhemmat versiot eivät lue. Jos käytetty VST3 puuttuu, avaus voi epäonnistua. Säilytä alkuperäinen tiedosto.
