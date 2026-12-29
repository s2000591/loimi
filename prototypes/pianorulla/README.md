# Pianorullan prototyyppi 0.1.0

Hiirellä käytettävä pianorulla [tehtävän 10](../../docs/10-pianorulla-prototyyppi.md) mukaan. Erillinen esikatseluohjelma, esimerkkikuvio muistissa. Ei ääntä, VST3:a eikä tallennusta.

![Pianorulla 1480 × 760](kuvat/pianorulla-1480x760.png)

## Valmis ohjelma

GitHub Actionsin **Pianorulla Windows** -koonti kääntää ja testaa haaran. Lataa ajosta paketti **Pianorulla-Windows**, pura se ja käynnistä Pianorulla.exe.

## Kääntäminen Windowsissa

Aja Loimin juuressa. Samat työkalut kuin pääohjelmassa.

```powershell
./Dependencies.ps1
cmake -S prototypes/pianorulla -B build-pianorulla -A x64
cmake --build build-pianorulla --config Release --parallel 3
ctest --test-dir build-pianorulla -C Release --output-on-failure
./build-pianorulla/Pianorulla_artefacts/Release/Pianorulla.exe
```

Pelkät nuottioperaatiot voi testata ilman JUCEa valinnalla `-DPIANORULLA_CORE_ONLY=ON`.

## Käyttö

| Ele | Toiminta |
| --- | --- |
| Oikea painike | Työkalupaletti kursorin ympärille. Napauta työkalua, tai paina, vedä ja päästä. |
| Valinta | Napauta tai rajaa. Vedä keskeltä: siirto. Vedä reunasta: venytys. Koskee koko valintaa. |
| Kynä | Vedä nuotti oikean mittaiseksi. Olemassa olevan nuotin päällä toimii kuten Valinta. |
| Kumi | Napauta tai pyyhkäise. Yksi pyyhkäisy on yksi kumottava muutos. |
| Kopio | Vedä nuottia tai valintaa: alkuperäinen jää paikalleen. |
| Monista | Kopio heti valinnan perään, täysien neljäsosien päähän |
| Voimakaista | Vedä pylvästä tai pyyhkäise monen yli. Valitut muuttuvat yhdessä. |
| Keskipainike, rulla, vierityspalkit | Näkymän siirto |
| Aikaviivain | Vedä sivulle: vieritys. Vedä alas tai ylös: zoom. Rulla: zoom. |
| Rulla koskettimien päällä | Sävelten zoom |

Siirto ja kopiointi liikkuvat ruudun askelin, joten ruudukon väliin soitettu nuotti säilyttää poikkeamansa. Sävelten nimet ovat samat kuin trackerissa: keski-C on C-5.

## Käytettävyyden säätäminen

**Säädöt** oikeassa alakulmassa avaa paneelin, joka vaikuttaa heti. Valinnat säilyvät tiedostossa `%APPDATA%\Loimi\pianorulla.json`. **Kopioi tekstinä** laittaa ne leikepöydälle.

| Muutettava asia | Tiedosto |
| --- | --- |
| Uusi säätö: yksi jäsen ja yksi rivi, paneeli ja tiedosto seuraavat | `Source/Tuning.h` |
| Paletin muoto ja toiminta | `Source/Palette.h` |
| Hiirieleet ja piirtäminen | `Source/RollView.h`, osiot *gestures* ja *painting* |
| Yläpalkki ja tilarivi | `Source/PianoRoll.h` |
| Värit, kuvakkeet, kursorit | `Source/Look.h` |
| Nuotit, siirto, venytys, kumoaminen, rivien nimet ja oktaavijako | `Source/Core.h` |

`PianoRoll` on upotettava komponentti. Se lukee ja muuttaa dataa vain `Document`-rajapinnan kautta. Veto näkyy luonnoksena, ja valmis muutos annetaan yhtenä `Edit`-toimenpiteenä (nuotit ennen ja jälkeen).

## Testitulokset 29.12.2026

Linux x64, GCC 13.3 ja Windows x64, Visual Studio 2022 ([koonti](https://github.com/s2000591/loimi/actions/runs/52499301782)). JUCE 9.0.8 (`f01dd34`), Release.

| Testi | Tulos |
| --- | --- |
| core | Kopio 257 → 1217 kestolla 513, siirto 257 → 497, reunat, ryhmän rajat, kumoaminen |
| view | Tehtävän työnkulku simuloiduilla hiiritapahtumilla: paletti myös nurkissa, kolmen nuotin piirto, venytys molemmista reunoista, siirto, kopio, voimakkuus, vapaa ajoitus, kumi, kumoa ja tee uudelleen. Ruudukko ja zoom eivät muuta nuotteja. |
| Oikea osoitin (xdotool), vain Linux | Paletti vedolla, piirto, kumi, venytys ja näkymän siirto toimivat avatussa ikkunassa. |
| Koot | Kuvat 1480 × 760 ja 2700 × 1060 tarkistettu silmämääräisesti |

**Testaamatta:** 125 %:n skaalaus ja käyttötuntuma oikealla hiirellä.

## Avoimet kysymykset

Kokeiltavissa säädöistä:

1. Onko 2 × 2 -paletti nopein, vai rivi?
2. Jääkö kopiotyökalu päälle kopioinnin jälkeen?
3. Pitäisikö kynän muokata olemassa olevaa nuottia vai aina piirtää uusi?
4. Vierittääkö vai zoomaako rulla nuottien päällä?

Päätettävä ennen F3-integraatiota:

5. Mitä tapahtuu, kun samalle sävelelle tulee päällekkäisiä nuotteja? Nyt molemmat jäävät.
6. Saako nuotti jatkua patternin lopun yli? Nyt saa, mutta sen alku pysyy patternissa.
7. Nuotin oma valikko (jako, mykistys, ominaisuudet) puuttuu. Tuleeko se samaan palettiin?
