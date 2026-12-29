# Koepenkki 0.0.1 · 29.12.2026

[Loimi](../README.md) · [Windows-koonti ja testit](https://github.com/s2000591/loimi/actions/runs/52483892035) · [Koepenkissä testattu lähde](https://github.com/s2000591/loimi/tree/46ec8de5ff5cf474be33c08eeeb24dc302461179)

## Mitä testattiin

Windows x64 Release, C++20, Tracktion Engine 3.5.0 (`f222a3b23ccf4d3ffd4abe1c5eea9ae5e75b76d2`), JUCE 9.0.8 (`f01dd340875e9858201327f703ea0ecea26a1623`). CI käänsi Muuntajan lähteestä `9247c9bd0c18d14de2399121cdecd029a0f70f92` samalla JUCElla. Julkaistua Muuntaja-binääriä ei testattu tässä ajossa.

| Testi | Havainto |
| --- | --- |
| patterns | 16 rivin kuvio toistuu kahdesti 32 rivillä. Toinen nuotti jatkuu rajan yli. A ja B jakavat sävelkorkeudet ja alkuhetket. |
| muuntaja | Kaksi VST3-instanssia. Ensimmäisen editorin luonti ja tuhoaminen onnistui 10 kertaa. Valittiin B, asetettiin Hehku 70 prosenttiin ja kirjoitettiin Tracktion Edit. |
| reload | Uusi prosessi luki B-valinnan ja Hehkun arvon 0,7. Vienti tuotti 480 000 stereokehystä, 48 kHz, 32-bittinen liukuluku. |

Ensimmäinen yli 0,00001:n näyte oli vasemmalla 12 001 ja oikealla 12 002. Odotettu nuotin alku oli 12 000. Kanavahuiput olivat 0,0991 ja 0,1001. Tiedoston lopusta tarkistetussa 9 000 näytteen jaksossa oli hiljaista. Testi todentaa signaalin yhteislähdössä. Se ei eristä raitoja eikä mittaa laiteviivettä.

## Kokeile Windowsissa

1. Pura paketti ja käynnistä Loimi.exe. Valitse Äänilaite. Pidä ensin kuuntelutaso matalana.
2. Vedä luotettu Muuntaja.vst3-kansio ikkunaan. Molemmat raidat saavat itsenäisen instanssin samasta soittimesta. Fyysiset MIDI-tulot ohjataan ensimmäiselle raidalle. Testaa tarvittaessa ilman muita MIDI-laitteita.
3. Paina F6. Vaihda A/B pitkän basson aikana. Sävelten kesto ja voimakkuus vaihtuvat ensimmäisellä raidalla. Kuuntele, jatkuuko basso ilman uutta aluketta tai katkosta. Pysäytä F8:lla.
4. Muuta Soitin 1 -ikkunan Hehkua, tallenna, sulje Loimi ja palauta käynnistyksen jälkeen. Vaihda Soitin 2:n asetusta ja varmista, että ensimmäinen säilyy.
5. Vie WAV pysäyttää toiston. Odota viennin valmistumista ja avaa Kansio. Viennissä on kahdeksan sekunnin kuvio ja kaksi sekuntia jälkisoinnille. Pidemmät hännät voivat katketa.

## Rajat

Tämä on tekninen koe. Sama kahdeksan sekunnin aikajana sisältää kaksi eripituista kuviota. A/B kirjoittaa ensimmäisen MIDI-klipin uudelleen heti. Vaihdon kvantisointi, dynaaminen live-ajastus ja trackerin nuottieditori ovat myöhempiä vaiheita. Vienti on synkroninen ja voi hetkeksi pysäyttää käyttöliittymän. Käytä vain luotettuja plugineja ja omia tallennuksia. Plugin ladataan samaan prosessiin. Erillistä skanneria, kaatumissuojausta tai tallennushistoriaa ei vielä ole.

Testaamatta ovat fyysinen ASIO- ja MIDI-laitteisto, soivan projektin ikkunanvaihto, pitkän äänen katkeamattomuus reaaliajassa, yksittäisten raitojen vertailu ja näyttöjen DPI-vaihto.
