# Arkkitehtuuri, julkaisu ja käyttäjäskriptit

Suunnittelumuistio 31.12.2026. **Loimi 0.16.0 ei suorita käyttäjäskriptejä.** Julkaisun voi tehdä ilman niitä. Ensin tarvitaan vakaa tapa lukea valinta ja toteuttaa peruttavia muokkauksia ilman näppäimistön tai ikkunan jäljittelyä.

## Päätös 31.12.2026

**Kehittäjä:** skriptejä ei tehdä nyt. Uudet ominaisuudet voi aina tehdä suoraan koodiin. Arkkitehtuuri pidetään silti sellaisena, että skriptit voi lisätä myöhemmin. Alla oleva Lua-suunnitelma on varalla eikä sillä ole toteutuslupaa. Uuden koodin neljä sääntöä ovat tiedostossa [AGENTS.md](../AGENTS.md).

Tilanne versiossa 0.16.0 ja Clauden suositus etenemisestä:

| Sääntö | Nyt | Milloin |
| --- | --- | --- |
| Muokkaus erillään ikkunasta | Osien muokkauksella on oma komento. Moni Ctrl+K:n toiminto kulkee vielä näppäinkäsittelijän kautta. | Vähitellen, luontevasti `TrackerView.h`:ta pilkottaessa |
| Yksi muutos, yksi kumousaskel | Toimii nuoteissa. Mikserillä, audiolla ja automaatiolla on omat historiansa. | Uusissa toiminnoissa heti. Yhteinen historia ei ole etusijalla. |
| Pysyvät tunnisteet | Puuttuvat | Pian sen jälkeen, kun [raidan merkitys](26-raidat-ja-osat.md) on päätetty. Muuttaa tallennusmuotoa, joten vanhojen projektien muunnos on testattava. |
| Pysyvät komentonimet | Puuttuvat | Komentohakua seuraavan kerran muokattaessa |

## Toteutettu raja

- Tracker.h omistaa musiikkitilan. Grid::Snapshot jakaa muuttumattomat kuviot, tallentaa osajärjestyksen ja palauttaa aktiivisen työpuskurin tarvittaessa. Tämä edellyttää commit-kutsua ennen tilannekuvaa. Raidan lisääminen tai poistaminen tyhjentää edelleen historian.
- TimelineCache.h laskee nuottitapahtumat uudelleen muuttuneille sijoituksille. Avaimeen kuuluvat muuttumaton kuvio, alkukohta, pituudet, transponointi ja mykistys. Kohderaitojen yhdistely ja mahdollinen aikajärjestys tehdään edelleen joka synkronoinnissa. Vertailutoteutus on State::timelines.
- SectionCommand.h kuvaa yhden osamuutoksen ilman JUCEa. prepare tarkistaa kohteet ja tuottaa muutossuunnitelman. ArrangeMedia.h soveltaa sen nuotteihin, WAV-alueisiin ja käyriin. Tämä on ensimmäinen sisäinen komento. Sen enum-arvoja tai vaihtuvia indeksejä ei tule julkaista ulkoisena rajapintana.
- CommandPalette.h kokoaa komentohaun. Se tuntee edelleen näkymän ja osa komennoista kulkee näppäinkäsittelijän kautta. Recovery.h vastaa kopioinnin ajasta, poluista ja kierrosta. Session vastaa edelleen Tracktionin tilasta. Pluginien tilan luku tehdään käyttöliittymäsäikeessä, joten iso projekti voi hetkeksi hidastaa käyttöliittymää.

## Seuraavat rakenteelliset muutokset

1. Erota dokumentin elinkaari, kuljetus ja äänityksen tilakone View-luokasta. Siirrä ensin yhden toiminnon kaikki kutsujat saman komennon taakse. Käytä erillisiä rajapintoja tilan lukemiseen ja muuttamiseen. Jätä piirto ja näppäinkartta näkymään.
2. Lisää dokumentin sukupolvi ja pysyvät tunnisteet raidoille, kuvioille ja sijoituksille ennen vaihtoehtoisia sovituksia. Vanha indeksi ei saa osua uuteen raitaan poiston jälkeen. Testaa tallennus ja vanhan tiedoston muunnos. Yhteiset soittimet, mikseri ja kuviot kuuluvat projektiin. Järjestys, WAV-leikkaukset ja käyrät kuuluvat [sovitusversioon](30-sovituksen-jatko.md).
3. Yhdistä kumous ensin musiikkidatan muokkauksille. Tarkista koko muutoserä ennen ensimmäistä kirjoitusta. Valmistele palautus myös virheelle, joka tapahtuu kesken muutoksen. Tee yhdestä erästä yksi kumousaskel. Nykyiset erilliset mikseri-, audio- ja automaatiohistoriat säilyvät siihen saakka.
4. Siirrä komentohaun tekstit ja pikanäppäimet pysyvien komentotunnisteiden rinnalle. Samaa komentoa pitää voida testata ilman ikkunaa. Validoi toiston muokkauslukko, äänitys ja kohteen tyyppi myös komennon suoritushetkellä.
5. Lisää vasta sitten kokeellinen skriptiadapteri. Globaali kuviovarasto voi myöhemmin palauttaa samat erilliset kuvioarvot kuin skripti. Määrittele erikseen tiedostojen käyttö ja puuttuvien soittimien käsittely.

## Kieli ja ensimmäiset käyttötapaukset

Ensisijainen ehdotus on **Lua**, yksi rajattu tulkki ja pieni versioitu rajapinta. Lua on upotettavissa C++-ohjelmaan. Liitä sen lisenssi jakeluun, jos tulkki otetaan käyttöön. Python sopisi erilliseen analyysi- tai eräajotyökaluun, jos sille tulee konkreettinen tarve. Toisen sisäisen tulkin tai natiivien laajennusten ylläpito kasvattaisi julkaisu- ja testaustyötä.

Kokeile ensin käyttäjän omia työkaluja. Yksi tasaa valitun blokin voimakkuuksia säilyttäen aksentit, toinen irrottaa kertauksen basson ja kolmas listaa käyttämättömät kuviot. Käyttäjä voi sitoa työkalun pikanäppäimeen tai hakea sen Ctrl+K:lla. Ensimmäinen versio ei tarvitse omaa ikkunakirjastoa, DSP:tä eikä tapahtumakuuntelijoita.

### Ehdotettu sopimus

- Skripti saa kopion valinnasta, aikayksikön, dokumentin ja sovituksen tunnisteet sekä muutosnumeron. Palauta rajattu lista nimettyjä muokkauksia. Valinta voi sisältää tyhjiä soluja, katkaisuja ja useita nuotteja. Säilytä ajoitus, kanava, tarkka velocity ja portin pituus, ellei muutos koske niitä.
- Anna käyttäjälle esikatselu. Näytä myös jaetun kuvion muut käyttökohdat ja valinta irrottamiseen. Hylkää vanhentunut tulos, jos kohde vaihtui skriptin aikana. Virhe, keskeytys tai hylkäys jättää projektin ja historian ennalleen.
- Pidä projektit avattavina ilman skriptejä. Tallenna lopputulos tavallisena Loimi-datana. Projektin avaaminen ei suorita koodia. Käyttäjä asentaa ja käynnistää työkalut erikseen.
- Älä välitä JUCE-, Tracktion- tai VST3-osoittimia. Älä suorita skriptejä audioketjussa. Aloita vain omista luotetuista tekstiskripteistä, salli määritellyt kirjastot ja rajoita muistia, suoritusaikaa ja tuloksen kokoa. Ei tiedosto-, prosessi-, verkko- tai natiivimoduulien käyttöä oletuksena. Ennen ulkopuolisten työkalujen jakamista arvioi käyttöjärjestelmätasolla rajoitettu erillisprosessi. Pelkkä tulkin rajoittaminen ei takaa eristystä.
- Ennen julkista rajapintaa testaa väärä versio, virheelliset kohteet, peruutus, aikakatkaisu, valtava tulos, projektilataus kesken ajon, linkitetyt kuviot, kumous ja avaaminen koneessa ilman skriptiä.

Lähteet: [Lua ja upottaminen](https://www.lua.org/about.html), [C-rajapinta ja tekstimuotoinen lataus](https://www.lua.org/manual/5.4/manual.html), [lisenssi](https://www.lua.org/license.html). Kieliversiota ei ole lukittu.
