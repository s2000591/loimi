# Loimi 0.16.0 · Testipäiväkirja 31.12.2026

Katso myös [palautusohje](32-vakaus.md) ja [arkkitehtuurin jatkosuunnitelma](33-arkkitehtuuri.md).

## Trackerin kumoushistoria

Linux, GCC 14.2, C++20, -O2. Vertailukohta 0.15.0 (c15329e). Testi luo Grid-olion, lisää 63 linkitettyä toistoa, tyhjentää alkuhistorian ja kirjaa 256 peräkkäistä nuottimuutosta kutsumalla put ja commit. Lopuksi 128 kumousta ja 128 palautusta. Kaksi toistoa raitamäärää kohti. Taulukossa ensimmäinen mittaus.

| Raitoja | Ennen, 128 muutosta | Nyt, 128 muutosta | Nyt, 256 muutosta |
|---|---:|---:|---:|
| 4 | 16,70 MiB | 4,70 MiB | 4,70 MiB |
| 16 | 55,09 MiB | 7,08 MiB | 7,09 MiB |
| 32 | 106,51 MiB | 10,26 MiB | 10,26 MiB |

32 raidalla vähennys oli noin 90 %. Mittari laski testiohjelman korvaaman tavallisen operator new/delete -parin kautta kulkevien varausten käytettävissä olevat tavut (malloc_usable_size). Vertailu alkaa ennen ensimmäistä nuottimuutosta. Jokaisen Grid-olion tuhoamisen jälkeen näiden varausten erotus alkutasoon oli nolla. Rajaus ei kata koko prosessia, JUCEa eikä VST3-osoitteistoa.

## MIDI-tapahtumien laskenta

Samassa Linux-ympäristössä 32 raitaa, 64 toisiinsa linkitettyä osaa, 64 riviä osassa ja yksi nuotti kahdeksan rivin välein jokaisen raidan ensimmäisessä sarakkeessa. Ensimmäisen raidan ensimmäinen sävel vaihtui joka kierroksella. Mittaus käsitti commit-kutsun sekä tapahtumien muodostuksen. Ensin täysi laskenta, sitten lämmitetty välimuisti, 300 kierrosta kummallakin.

| Toteutus | Keskiarvo | Ensimmäisen raidan tapahtumia yhteensä |
|---|---:|---:|
| State::timelines | 1,414 ms | 153 600 |
| TimelineCache::build | 0,255 ms | 153 600 |

Viimeisellä kierroksella laskettiin 64 sijoitusta uudelleen 2 048:sta. Aika on yhden synteettisen kokeen tulos. Äänilaitteen viive ja pluginien DSP jäävät sen ulkopuolelle. Tapahtumien sisällön tarkistaa erikseen [StabilityTest](../tests/StabilityTest.cpp) vertaamalla kaikkia raitoja täyteen laskentaan 2 000 muokkauksen ja kumouskierroksen ajan.

## Muistivirheiden tarkistukset

Paikalliset Placement-, Arrangement-, Playback-, Tracker- ja Workspace-testit sekä uusi Stability-testi läpäisivät ASan- ja UBSan-ajot. Paikallinen LeakSanitizer ei voinut suorittaa tarkistusta ptrace-rajoituksen vuoksi. Vuototarkistus ajettiin [GitHubin Linux-ajossa](https://github.com/s2000591/loimi/actions/runs/52974432413) Clangilla, 10/10 läpi. Työnkulku on [memory.yml](../.github/workflows/memory.yml). Windowsin sovellus ja testipluginit eivät sisälly tähän tarkistukseen.

## Windowsin istuntojen elinkaari

Jokainen kierros luo uuden projektin, asentaa soittimen kahdesti, lisää efektin, poistaa sen ja lisää uuden, muuttaa nuotin, kirjoittaa palautuskopion, tuhoaa istunnon ja lataa kopion toiseen istuntoon. Tarkistetaan soitin, efektien määrä ja nuotti. Ensimmäinen kierros testaa myös nimeämättömän työn sekä määräajan ja kiireisen tilan. Lopuksi tarkistetaan, että projektista on viisi kopiota.

- [Ajo A](https://github.com/s2000591/loimi/actions/runs/52972214809) läpäisi 13/13 Windows-testiä ja 10/10 pikatestiä. Kahdeksan kierrosta sovelluksen alustuksen sisällä ilman erillistä viestijonon käsittelyä. Prosessin yksityinen muisti kasvoi 36,32 MiB:stä 182,23 MiB:iin. Kahvoja oli 306 joka kerta.
- [Ajo B](https://github.com/s2000591/loimi/actions/runs/52974432506) läpäisi samat sarjat. 16 kierrosta, jokaisen jälkeen 300 ms Windowsin viestien käsittelyä, viimeisen jälkeen 2 s. Kahvoja 306. Viimeisen kierroksen aikana muisti laski 157,36 MiB:stä 104,47 MiB:iin. Tulos kannusti seuraamaan purkua pidempään.
- [Ajo C, Windows](https://github.com/s2000591/loimi/actions/runs/52976567047) ja [Linux](https://github.com/s2000591/loimi/actions/runs/52976567028), koodi d3d3742. Windows 13/13, pikatestit 10/10 ja Linuxin muistivirhesarja 10/10. Sama testi kuin ajossa B, mutta viestien käsittelyä jatkettiin viimeisen kierroksen jälkeen yhteensä 15 s. Pikatestit ovat täyden sarjan osajoukko.

### Ajo C · Mitattu yksityinen muisti (MiB)

| Kierros | Ennen viestien käsittelyä | Käsittelyn jälkeen | Kahvat |
|---:|---:|---:|---:|
| 1 | 36,54 | 24,46 | 306 |
| 2 | 44,45 | 33,14 | 306 |
| 3 | 52,35 | 40,11 | 306 |
| 4 | 59,46 | 48,15 | 306 |
| 5 | 67,45 | 56,70 | 306 |
| 6 | 74,78 | 64,63 | 306 |
| 7 | 82,41 | 75,09 | 306 |
| 8 | 90,41 | 80,21 | 306 |
| 9 | 97,44 | 87,86 | 306 |
| 10 | 105,30 | 96,96 | 306 |
| 11 | 112,55 | 105,76 | 306 |
| 12 | 120,86 | 121,13 | 306 |
| 13 | 135,58 | 126,39 | 306 |
| 14 | 143,21 | 136,41 | 306 |
| 15 | 150,57 | 141,80 | 306 |
| 16 | 158,16 | 105,90 | 306 |

Viimeisen kierroksen 2 sekunnin näytteen jälkeiset havainnot. Prosessi käsitteli viestejä ilman uusia projektitoimintoja.

| Sekunteja yhteensä | MiB | Kahvat |
|---:|---:|---:|
| 3 | 82,21 | 306 |
| 4 | 56,58 | 306 |
| 5 | 30,48 | 306 |
| 6 | 20,18 | 301 |
| 7 | 20,18 | 301 |
| 8 | 20,18 | 301 |
| 9 | 20,18 | 301 |
| 10 | 20,18 | 301 |
| 11 | 20,18 | 301 |
| 12 | 20,18 | 301 |
| 13 | 20,18 | 301 |
| 14 | 20,18 | 301 |
| 15 | 20,18 | 301 |

**Tulkinta** — Kuorman aikana havaittiin merkittävä tilapäinen muistipiikki. Kuudennesta sekunnista lähtien muisti pysyi 20,18 MiB:ssä ja kahvoja oli 301. Kasvu ei jäänyt pysyväksi tässä kokeessa. Mittaus ei yksilöi vapauttajaa eikä poissulje pieniä vuotoja. Testin raja verrattuna viidenteen kierrokseen on +64 MiB ja +32 kahvaa 15 sekunnin jälkeen. Raja on regressiohälytys, ei hyväksyttävän käyttäjäprojektin muistibudjetti.

## Vielä kokeilematta

- Ulkopuoliset VST3-editorit ja omat ASIO-laitteet, pitkä toisto ja usean tunnin työ.
- Prosessin pakotettu lopetus ja ihmisen tekemä palautus valikosta. Testi avasi automaattikopion uudessa istunnossa saman prosessin sisällä.
- Äkillinen levytilan loppuminen, kadonneet pluginit sekä kadonneet WAV-lähteet palautuspolussa.
