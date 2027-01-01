# Loimi

Loimi on omaan musiikintekoon suunniteltu Windows-työasema. Siinä samaa musiikkia voi kirjoittaa trackerilla, muotoilla pianorullassa ja sovittaa itsenäisesti toistuvista kuvioista.

**0.16.0 · Windows x64** — [Muutosloki](CHANGELOG.md) · [Kuviot ja soittimet](docs/20-kuviot-ja-soittimet.md) · [Audioraidat](docs/18-audio.md) · [MIDI-äänitys](docs/17-midi.md) · [Automaatio](docs/16-automaatio.md) · [Pianorulla](docs/15-pianorulla.md) · [Mikseri ja raidat](docs/13-mikseri.md) · [Sovitus](docs/19-sovitus.md) · [Trackerin perusnäppäimet](docs/09-tracker.md) · [Käytettävyyskatsaus](docs/21-kaytettavyys.md)

**0.16.0** · [Palautuskopiot ja diagnostiikka](docs/32-vakaus.md) löytyvät komentohaulla Ctrl+K. [Testitulokset](docs/34-testitulokset-016.md) · [Arkkitehtuuri ja skriptit](docs/33-arkkitehtuuri.md).

[Pluginiselain](docs/21-pluginikirjasto.md) avautuu soittimiin Ctrl+I:llä ja efekteihin Ctrl+Shift+I:llä. [Kuntokartoitus ja koekappaleen testilista](docs/31-kuntokartoitus.md).

Soittimen lataamisen jälkeen voit koesoittaa nuotteja suoraan trackerissa ennen F6:ta. Piste tyhjentää kursorin kentän myös silloin, kun muualla on blokkivalinta.

Trackerin raitaotsikon M mykistää raidan ja S soolottaa sen. Kursorin raidalla vastaavat näppäimet ovat Ctrl+F10 ja Shift+F10. Vasemman reunan M- ja S-laskureista poistat kaikki raitamykistykset tai raitasoolot kerralla.

Ctrl+L avaa [trackerin osalistan](docs/09-tracker.md). Ctrl+Enter lisää aiemman osan uudelleen. [Sovituksessa](docs/19-sovitus.md) Shift valitsee osavälin ja F6 kierrättää sen. Ctrl+B avaa [kuviovaraston](docs/29-kuviovarasto.md). Tallenna kokeilut uudella nimellä (L8).

Ctrl+G avaa vaakasuuntaisen sovituksen. F9 avaa audioraidan. Voit pudottaa WAV-tiedoston tyhjälle raidalle tai äänittää äänikortilta. Trackerissa REC tai Ctrl+R tallentaa MIDI-soiton valitun raidan kuvioon. MIDI-valikosta valitset tulon, metronomin ja harjoituskierroksen. F2 avaa trackerin, F3 pianorullan ja F4 automaation. Voit piirtää VST3-soittimien, efektien ja mikserin säätöjä kappaleen aikajanalle. Ctrl+M avaa mikserin ja Ctrl+T raitavalikon. Käytössä on 1–32 raitaa, 1–4 näkyvää nuottisaraketta raidalla, omat efektiketjut ja stereo-master. Voit avata aiempia Loimi-projekteja. Tallenna ensimmäinen kokeilu eri nimellä. Uusi L6-muoto edellyttää versiota 0.7.3 tai uudempaa. Käyrät tallentuvat projektin mukana.

## Ensimmäinen minuutti

1. Avaa Loimi. Tyhjä kappale, ensimmäinen raita ja nuottikursori ovat jo valmiina.
2. Valitse raidan otsikosta **+ VST3 → Muuntaja** tai pudota .vst3-kansio raidalle.
3. Paina Alt+4 ja kirjoita B Q E Q eli G–C–E–C. Piste tyhjentää virheen paikallaan. F6 käynnistää patternin.
4. Paina F3. Valitse oikealla painikkeella kynä ja piirrä sointu. Palaa trackeriin F2:lla.
5. Muuta sointia, tallenna ja avaa kappale uudelleen. Sama soitin, säädöt, rivit ja ajoitus palaavat.

Ensimmäisen testin mittari on, onnistuuko tämä ilman ohjeita. Ensimmäinen skannaus ja äänilaitteen mahdollinen valinta mitataan erikseen.

## Suunnitelmat

**Kaikille tekijöille, myös Claudelle ja GPT:lle:** käytä uudessa tekstissä ja käyttöliittymässä [sanaston](docs/25-sanasto.md) termejä.

[Koepenkki 0.0.1 – testitulokset ja kokeiluohje](docs/08-koepenkki.md)

| Dokumentti | Kysymys |
| --- | --- |
| [Työskentely](docs/01-tyoskentely.md) | Mitä tapahtuu, kun painan näppäintä tai klikkaan raitaa? |
| [Näytöt ja ikkunat](docs/02-naytot.md) | Miten läppärillä näkee lukea ja studiossa mahtuu mikseri mukaan? |
| [Kappale ja toisto](docs/03-kappale.md) | Miten editorit, eripituiset loopit ja viritykset toimivat yhdessä? |
| [Tekninen rakenne](docs/04-tekniikka.md) | Mitä moottorilta odotetaan ja mitä pitää kokeilla ensin? |
| [Instrumenttien laajennukset](docs/05-laajennukset.md) | Miten Jousi, SID-X ja myöhemmin Pum voivat tarjota omia sarakkeita? |
| [Toteutusjärjestys](docs/06-vaiheet.md) | Millä kokeella kukin vaihe hyväksytään? |
| [Lisenssit ja jakelu](docs/07-lisenssit.md) | Mitä tarkistetaan ennen koodin tai ohjelman jakamista? |
| [Luonnokset, projektit ja ideat](docs/23-luonnokset-ja-ideat.md) | Miten riffit ja keskeneräiset kokeilut pysyvät tallessa ja löytyvät? |
| [Kuvioautomaatio](docs/24-kuvioautomaatio.md) | Miten säätöjen liu'ut ja käyrät kulkevat kuvion mukana? |
| [Sanasto](docs/25-sanasto.md) | Mitä raita, sarake, kuvio ja osa tarkoittavat? |
| [Raidat, sarakkeet ja osat](docs/26-raidat-ja-osat.md) | Onko raita soitin vai nuottikaista, ja mitä varastosta kopioidaan? |
| [Trackerin zoomaus](docs/27-tracker-zoom.md) | Miten näytetään nuotit, jotka osuvat rivien väliin? |
| [Mikserin jatkokokeilu](docs/28-mikserin-integraatio.md) | Voisiko EQ-käyrää säätää ja kompressorin vaimennusta seurata suoraan mikserissä? |
| [Omat miksaustyökalut](docs/36-miksaustyokalut.md) | Mitä Loimi voi tehdä miksauksessa, kun se näkee kaikki raidat, ja mitä omia työkaluja vielä tarvitaan? |
| [Sovituksen ja varaston jatkoideat](docs/30-sovituksen-jatko.md) | Globaali kuviovarasto, usean raidan vertailu ja rakennerivi |
| [Soittimen oma kieli](docs/35-soittimen-kieli.md) | Miten soitinta ohjataan sen omilla sanoilla ja grafiikalla, ja miten se voisi nähdä nuotit etukäteen? |
| [Ideoita muista DAWeista](docs/32-ideoita-muista-daweista.md) | Miten nuotin kesto näkyisi trackerissa, ja mitä muuta uusista DAWeista voisi ottaa? |

## Rajaus

Ensimmäinen käyttäjä on tekijä itse. Windows x64, VST3, ASIO ja MIDI ovat tärkeimmät ympäristöt. Sisäinen sampleri, oma efektikokoelma, lisäosakauppa ja muut käyttöjärjestelmät jäävät ulkopuolelle. Äänitys ja WAV-vienti käyttävät Tracktion Engineä.

Uusi ominaisuus tarvitsee esimerkin tilanteesta, jota se helpottaa. Jos se vie jatkuvasti tilaa, sen pitää palvella tavallista työskentelyä. Harvinaiset komennot saa näkyviin kohteen omasta valikosta.

## Lisenssi

Loimin oma lähdekoodi ja dokumentaatio ovat käytettävissä [GNU GPL:n version 3](LICENSE) tai valintasi mukaan minkä tahansa myöhemmän version ehdoilla (SPDX `GPL-3.0-or-later`). Ohjelmalla ei ole takuuta. Riippuvuuksien omat ehdot säilyvät, mukaan lukien JUCE:n [AGPLv3](AGPL-3.0.txt). Katso [lisenssit ja jakelu](docs/07-lisenssit.md).

## Loimin kääntäminen

Windowsissa voit käyttää [Loimi.bat](https://github.com/s2000591/loimi/raw/refs/heads/main/Loimi.bat)-tiedostoa. Kaksoisnapsautus hakee repon tai päivittää sen, kääntää muutokset, testaa ja käynnistää ohjelman.

[Paikallinen Windows-koonti ja päivitys](docs/12-windows.md). Aja PowerShellissä `.\Build.ps1` tai seuraavalla kerralla `.\Build.ps1 -Update`.

Tracktion Engine 3.5.0 (f222a3b) ja sen JUCE 9.0.8 (f01dd34). Windows x64, Visual Studio 2022 C++ -työkalut, CMake 3.24+, Git ja PowerShell. Aja lähdepuun juuressa. Jos purit mukana toimitetun loimi.tar.gz-tiedoston, riippuvuudet ovat jo vendor-hakemistossa, joten ohita Dependencies.ps1.

```powershell
./Dependencies.ps1
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
./build/Loimi_artefacts/Release/Loimi.exe
```

Perustesti tarkistaa patternit. Laajempi CI-testi kääntää Muuntajan erillisenä VST3-testisoittimena, kun sen lähteet ovat vendor/muuntaja-kansiossa. Muuntaja ei kuulu jakelupakettiin. Käytä vain luotettua VST3-soitinta, koska ensimmäinen koe lataa sen samaan prosessiin.

Vanha koepenkki käynnistyy komennolla `Loimi.exe --bench`. Pudota Muuntaja.vst3 ikkunaan. Valitse äänilaite, käynnistä F6:lla, vaihda A/B ja pysäytä F8:lla. Avaa Soitin 1, muuta Hehkua ja paina Tallenna. Sulje ohjelma, avaa uudestaan ja paina Palauta. Vie WAV pysäyttää toiston. Kansio avaa Musiikki-kansion alla olevan Loimi-koepenkin. Tallenna käyttää yhtä tiedostoa ja korvaa edellisen kokeen. WAV-vienti luo uuden tiedoston joka kerta.
