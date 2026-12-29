# Loimi

Loimi on omaan musiikintekoon suunniteltu Windows-työasema. Siinä samaa musiikkia voi kirjoittaa trackerilla, muotoilla pianorullassa ja sovittaa itsenäisesti toistuvista patterneista.

**Vaihe 0 · suunnittelu** — 29.12.2026. Repossa on suunnitelma. Ajettavaa ohjelmaa ei vielä ole.

## Ensimmäinen minuutti

1. Avaa Loimi. Tyhjä kappale, ensimmäinen raita ja nuottikursori ovat jo valmiina.
2. Valitse raidan otsikosta **Lisää instrumentti → Muuntaja**. Kirjoita osa nimestä tai valitse viimeksi käytetyistä.
3. Kirjoita G–C–E–C. Piste tyhjentää virheen paikallaan. F6 käynnistää patternin.
4. Muuta sointia, tallenna ja avaa kappale uudelleen. Sama soitin, säädöt, rivit ja ajoitus palaavat.

Ensimmäisen testin mittari on, onnistuuko tämä ilman ohjeita. Ensimmäinen skannaus ja äänilaitteen mahdollinen valinta mitataan erikseen.

## Suunnitelmat

| Dokumentti | Kysymys |
| --- | --- |
| [Työskentely](docs/01-tyoskentely.md) | Mitä tapahtuu, kun painan näppäintä tai klikkaan raitaa? |
| [Näytöt ja ikkunat](docs/02-naytot.md) | Miten läppärillä näkee lukea ja studiossa mahtuu mikseri mukaan? |
| [Kappale ja toisto](docs/03-kappale.md) | Miten editorit, eripituiset loopit ja viritykset toimivat yhdessä? |
| [Tekninen rakenne](docs/04-tekniikka.md) | Mitä moottorilta odotetaan ja mitä pitää kokeilla ensin? |
| [Instrumenttien laajennukset](docs/05-laajennukset.md) | Miten Jousi, SID-X ja myöhemmin Pum voivat tarjota omia sarakkeita? |
| [Toteutusjärjestys](docs/06-vaiheet.md) | Millä kokeella kukin vaihe hyväksytään? |
| [Lisenssit ja jakelu](docs/07-lisenssit.md) | Mitä tarkistetaan ennen koodin tai ohjelman jakamista? |

## Rajaus

Ensimmäinen käyttäjä on tekijä itse. Windows x64, VST3, ASIO ja MIDI ovat tärkeimmät ympäristöt. Sisäinen sampleri, oma efektikokoelma, lisäosakauppa ja muut käyttöjärjestelmät jäävät ulkopuolelle. Audioraitojen äänittäminen ja WAV-vienti kuuluvat tavoitteisiin.

Uusi ominaisuus tarvitsee esimerkin tilanteesta, jota se helpottaa. Jos se vie jatkuvasti tilaa, sen pitää palvella tavallista työskentelyä. Harvinaiset komennot saa näkyviin kohteen omasta valikosta.

## Lisenssi

Loimin oma lähdekoodi ja dokumentaatio ovat käytettävissä [GNU GPL:n version 3](LICENSE) tai valintasi mukaan minkä tahansa myöhemmän version ehdoilla (SPDX `GPL-3.0-or-later`). Ohjelmalla ei ole takuuta. Riippuvuuksien omat ehdot säilyvät, mukaan lukien JUCE:n [AGPLv3](AGPL-3.0.txt). Katso [lisenssit ja jakelu](docs/07-lisenssit.md).
