# Loimi 0.12.1 · Mikseri ja raidat

Avaa **Mikseri** tai paina trackerissa **Ctrl+M**. Ikkuna aukeaa valitun raidan kohdalta. Vasemman yläkulman nuolilla voi selata kanavasivuja, joiden koko riippuu ikkunan leveydestä. Stereo-master pysyy oikeassa reunassa. Mikserissä toimivat F5–F8 ja Ctrl+S. Esc tai Ctrl+M sulkee mikseri-ikkunan. Mikserin voi siirtää toiseen näyttöön ja jättää auki soittimen oman ikkunan viereen.

Kun mikseri on aktiivinen, vie hiiri kanavan päälle. **E** avaa ensimmäisen efektin editorin. **1–9** avaa vastaavan efektin ketjun järjestyksessä myös busseilla ja masterissa. Tyhjä paikka ei avaa mitään.

## Ensimmäinen miksaus

1. Lataa soittimet trackerissa ja käynnistä kierto F6:lla.
2. Säädä kanavan vaakaliu'ulla panorointia ja pystyliu'ulla tasoa. Kaksoisnapsauta palauttaaksesi keskikohdan tai 0 dB. Mittarit näyttävät vasemman ja oikean kanavan huiput. Punainen tarkoittaa yli 0 dB:n tasoa.
3. **Mute** mykistää raidan. **Solo** jättää kuultaviin sooloon valitut raidat. Tarkista nämä ennen vientiä.
4. Pudota luotettu .vst3-efekti mikserikanavalle tai paina **+ VST3 FX**. Trackerin otsikkoon pudotetaan edelleen soitin.
5. Avaa efektipainikkeesta ketju. Valitse efektin nimen alta Avaa, Ohita, Siirrä ylemmäs, Siirrä alemmas tai Poista. Numerot ilmaisevat käsittelyjärjestyksen. Sama toimii masterissa.
6. Tallenna Ctrl+S:llä trackerissa. Vie WAV käyttää samaa miksausta. Kahden sekunnin jälkisointi voi leikata pitkän kaiun.

Signaali kulkee soittimesta raidan efektien kautta raidan voimakkuuteen ja panorointiin. Raidat summataan ennen master-efektejä ja masterin lopputason säätöä. Erillistä automaattista normalisointia tai limitteriä ei ole.

## Raitojen hallinta

**Raidat** tai **Ctrl+T** avaa raitaluettelon. Uusi projekti alkaa neljällä raidalla. Lisää raita luo loppuun uuden tyhjän raidan. Voit valita raidan nimestä tai siirtyä Tabilla ja Shift+Tabilla. Tracker näyttää niin monta raitaa kuin ikkunaan mahtuu luettavasti. Kullakin raidalla on 1–4 näkyvää nuottisaraketta ja oma kuviopankki.

Raitoja voi olla 1–32. Raidan poisto koskee kaikkia osia, soittimen asetuksia ja raidan efektejä. Poisto kysyy vahvistuksen. Sekä lisääminen että poistaminen pysäyttävät toiston ja tyhjentävät trackerin kumoamishistorian. Ctrl+Z koskee trackerimuokkauksia. Tee tarvittaessa ensin kopio Ctrl+Shift+S:llä.

Loimi lukee ruudukon muodot L1–L7. Sovituksessa transponoidut sijoitukset vaativat tallennettaessa L7-muodon. Mikserin lisäkanavat tallennetaan erikseen samaan projektitiedostoon. Jos käytät niitä, tarvitset avaamiseen vähintään version 0.9.0. Jos käytetty VST3 puuttuu, avaus voi epäonnistua. Säilytä alkuperäinen tiedosto.

## Ryhmäbussit ja erillislähdöt

Muuta ikkunan leveyttä ja korkeutta reunasta. Pienimmällä sivulla on yksi kanava ja master. Liukusäätimen leveästä kahvasta voi tarttua myös keskiviivan ulkopuolelta.

1. Paina **+ Bussi**. Uusi kanava näkyy mikserissä viemättä nuottiraitaa.
2. Valitse esimerkiksi bassorummun ja virvelin **Out > Master** -valikoista sama bussi. Kummankin koko signaali kulkee omien efektien ja liukujen jälkeen bussiin. Lisää kompressori bussiin.
3. Bussin voi ohjata toiseen bussiin. Kiertävät reitit on estetty. Voit palauttaa kanavan suoraan masteriin. Ennen bussin poistoa irrota tulot ja poista sen efektit.
4. Pysäytä toisto. Valitse VST3-soittimen Out-valikosta **Avaa VST3-lisälähdöt**. Ensimmäinen lähtöpari jää soittimen raidalle. Muut tulevat uusille mikserikanaville, joilla on omat efektit, taso, panorointi, mykistys, soolo ja reititys. Valitse myös soittimen omasta käyttöliittymästä, mitä kuhunkin lähtöön menee.
5. Sulje lisälähdöt alkuperäisen raidan Out-valikosta ennen soittimen vaihtoa tai raidan poistoa. Poista lisälähtöjen efektit ensin. Sulkeminen poistaa lisäkanavien säädöt.

Erillislähdöt tukevat VST3-soittimen ilmoittamia lähtöjä enintään 64 audiokanavaan asti. Monolähtö menee kummallekin puolelle. Monikanavainen väylä jaetaan peräkkäisiin pareihin. Käytä ensin projektikopiota. Reititykset tallentuvat .loimi-tiedostoon ja koskevat WAV-vientiä. Bussit ovat ryhmäkanavia, rinnakkaisia send-säätimiä ei ole tässä versiossa.

## Efektihaku

**+ VST3 FX** etsii efektit VST3:n oletuskansioista ja käyttäjän omasta paikallisesta VST3-kansiosta. Lisää muita luotettuja hakemistoja **+ Kansio** -painikkeella. Ensimmäisellä kerralla luettelo täydentyy moduuli kerrallaan. Hae nimellä tai valmistajalla ja valitse kaksoisnapsautuksella. Myös **Tiedosto...** ja raahaus toimivat edelleen.

Loimi tutkii moduulit erillisessä prosessissa, joka saa enintään 20 sekuntia aikaa moduulia kohti. Prosessi käyttää samoja käyttäjäoikeuksia kuin Loimi. Käytä vain luotettuja lisäosia. Soittimet suodatetaan tuloksista. Asetukset ja tunnistetut moduulit tallentuvat tiedostoon `%APPDATA%\Loimi\effects-v1.xml`. Kesken jäänyt haku jatkuu, kun avaat luettelon seuraavan kerran. **Hae uudelleen** tarkistaa myös aiemmin tunnistetut moduulit.

## EQ ja Comp · 0.12.1

Jokaisella mikserikanavalla, myös bussilla ja masterilla, on kaksi pikapaikkaa. Tyhjä paikka ei lisää efektiä signaaliin. Avaa tyhjä paikka nimipainikkeella. Nuoli avaa valikon myös varatussa paikassa. Valitse **Kaikki VST3-efektit…**, jos luettelo on tyhjä tai haluamasi efekti puuttuu.

Lisää efektikirjastossa tagi **EQ** tai **Comp**. Näin löydät myös erikoisnimiset efektit. Valikko ehdottaa lisäksi nimen ja VST3-luokan perusteella sopivia efektejä. Dynamics-luokassa voi olla muitakin dynamiikkatyökaluja. Tagitetut ja tähdellä merkityt osumat ovat ensin. Kymmenen ensimmäisen jälkeen loput löytyvät kohdasta Muut.

- Nimi avaa ladatun efektin editorin. I/O-painike ohittaa tai palauttaa efektin.
- Nuolesta voit vaihtaa tai poistaa efektin ja vaihtaa EQ:n ja kompressorin järjestyksen. Vaihto säilyttää ohituksen, mutta korvaa vanhan efektin asetukset. Tallenna ennen vaihtoa, sillä mikserin kumous ei palauta poistettua efektiä.
- FX ja numero näyttävät koko ketjun pituuden. Avaa siitä todellinen käsittelyjärjestys. Pikapaikat ovat tavallisia saman ketjun efektejä, joten myös E ja 1–9 seuraavat ketjun järjestystä.
- Uudet pikapaikat tulevat oletuksena ennen tavallisia efektejä, EQ ennen kompressoria. Vanhoja efektejä ei siirretä pikapaikkoihin automaattisesti. Paikat tallentuvat projektin mukana.

[Myöhempi kokeilu](28-mikserin-integraatio.md)
