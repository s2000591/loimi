# Loimi 0.14.0 · Kuntokartoitus 31.12.2026

Lähtökohtana päähaaran 8c44865. Arvio perustuu lähdekoodiin, käyttöohjeisiin ja testien tarkastukseen. Windows-koonti 52 läpäisi täyden 12 testin sarjan (mukana Muuntaja, uudelleenavaus ja editori) sekä erilliset yhdeksän pikatestiä. Oikeiden ASIO-laitteiden viivettä, ulkopuolisia plugineja ja tuntien mittaista työskentelyä ei ole tässä mitattu.

**Suositus** — Tee kokonainen koekappale. Tallenna numeroituja kopioita ja pidä lähdeäänet mukana. Suurin kesken jäämisen riski liittyy työn palauttamiseen. Tavallisen stereomiksauksen voi jo viedä WAV-tiedostoon.

## Työvaiheet

| Vaihe | Toteutettu ja käytännön raja | Tarkistuskohta |
|---|---|---|
| Aloitus ja soittimet | VST3-haku erillisprosessissa, välimuisti, tagit, suosikit ja viimeisimmät. Valitsimet on eroteltu soittimiin ja efekteihin. Skannauksen eristys päättyy, kun plugini ladataan isäntään. | Source/EffectPicker.h, Session::install, tests/EditorTest.h |
| Kirjoitus | Tracker, pianorulla, MIDI-otto ja WAV-äänitys. Enintään 32 tracker-raitaa, 64 osaa ja 128 riviä osassa. Testaa oikealla koskettimistolla pitkät nuotit kiertorajalla. | Source/Tracker.h, TrackerView.h, tests/TrackerTest.cpp |
| Rakenne | Osalista ja sovitus jakavat saman kappaleen. Linkki jakaa nuotit, kopio erottaa ne. Osien mukana siirtyvät WAV ja automaatio. Häivytyksen läpi leikkaava muutos voidaan torjua. | Source/ArrangeMedia.h, TimelineEdit.h, tests/AutomationTest.h |
| Vaihtoehdot | Kappalekohtainen varasto, suosikit ja väliaikainen kuuntelu. Ajastettu vaihto on likimääräinen. Kokonaisen sovituksen vertailu edellyttää vielä projektikopioita. | Source/PhraseBrowser.h, [jatkoideat](30-sovituksen-jatko.md) |
| Miksaus | EQ- ja kompressoripaikat, efektiketjut, ryhmäbussit, sisäkkäiset reitit, monilähtösoittimet ja master. Erillistä rinnakkaista send-tason säätöä en löytänyt. | Source/Mixer.h, Session::route, tests/EditorTest.h |
| Automaatio ja kumous | Kappaleen käyrät ja osien mukana kopiointi toimivat. Kuviokohtainen automaatio on [suunnitelma](24-kuvioautomaatio.md). Eri näkymien kumoushistoriat ja soittimen vaihto eivät muodosta yhtä palautusketjua. | Source/AutomationView.h, ArrangeMedia.h, TrackerView.h |
| Tallennus ja avaus | Tallennus väliaikaistiedoston kautta, pluginien tila mukana. L8 vaatii sitä tukevan version. Uusi sessio ladataan ennen nykyisen vaihtoa. Puuttuva VST3 voi keskeyttää avauksen. WAV on tiedostoviite. | Session::save ja restore, View::open, tests/WaveTest.h |
| Vienti | Vie WAV käyttää masterefektejä, 48 kHz ja 32 bittiä, stereo, lopussa kaksi sekuntia lisäaikaa. Pitkä kaiku voi katketa. Puuttuva WAV estää viennin. Erillisraitojen erävientiä ei löytynyt. | Session::render, Bench::render, tests/EditorTest.h |

## Korjausjärjestys koekappaleen jälkeen

1. **Työn säilyminen.** Toteuta kiertävät palautuskopiot myös nimeämättömälle työlle. Testaa pakotettu sulkeminen ja palautus erilliseen tiedostoon. Pelkkä turvallinen käsitallennus ei kata viime tallennuksen jälkeen tehtyä työtä.
2. **Puuttuvat riippuvuudet.** Avaa projekti ohitetuin pluginein, säilytä niiden tilat ja tarjoa puuttuvien WAV-tiedostojen uudelleenhaku. Testaa projektikopiolla, että palautettu plugini saa asetuksensa takaisin.
3. **Vienti.** Anna valita efektihännän kesto ja erillisraidat. Päätä erikseen bussien ja masterin käsittely, jotta niitä ei lasketa vahingossa kahdesti.
4. **Käytettävyys.** Yhdistä pluginien selaus ja tee kohderaita näkyväksi. Kerää koekappaleesta esimerkit sendien ja laajemman kumouksen tarpeesta ennen isompaa remonttia.

## Koekappaleen hyväksymistesti

- Käynnistä tyhjästä. Lataa oma VST3, äänitä MIDIä ja tuo WAV. Tarkista rytmi ja kohdistus kuuntelemalla.
- Tee A–B–A osalistassa. Irrota jälkimmäinen basso, kuuntele vaihtoehto ja peru. Hyväksy toinen. Varmista ensimmäisen A:n säilyminen.
- Piirrä automaatio osarajan yli. Siirrä kaksi osaa, kumoa ja tee uudelleen. Tarkista klippien alut ja käyrän rajat.
- Ohjaa kaksi raitaa bussiin, lisää efekti ja pitkä kaiku. Tallenna uutena, sulje Loimi kokonaan ja avaa tiedosto uudestaan.
- Vertaa F5-toistoa WAV-vientiin etenkin lopun, bussien, automaation ja mykistysten kohdalla. Kirjaa ensimmäinen poikkeama, osanumero, plugini ja toistovaiheet.
