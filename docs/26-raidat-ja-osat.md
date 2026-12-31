# Raidat, sarakkeet ja osat

[Loimi](../README.md) · Kirjattu 30.12.2026 keskustelusta. **Ei toteutuslupaa:** pohdinta on kesken. Termit ovat [sanaston](25-sanasto.md) mukaisia.

## Lähtökohta

Kehittäjä: trackerinäkymässä, kuvioiden järjestelyssä ja raitojen merkityksessä on vielä mietittävää. Moni nykyinen ratkaisu on tehty jotenkin, jotta on saatu jotain toimivaa. Nykyistä toteutusta ei siis pidä tulkita suunnittelupäätökseksi.

## Varastosta kopioidaan

**Kehittäjän periaate:** kukaan ei viittaa suoraan varastossa olevaan kuvioon, vaan varastosta kopioidaan.

Ennen versiota 0.13.0 koodi toimi toisin. Osat viittaavat raidan kuvioiden numeroihin (`Part::ids`), ja Ctrl+D (`insertPart`) tekee osan, joka käyttää kaikilla raidoilla samoja kuvioita. Muutos kuuluu silloin molemmissa osissa. Ctrl+Shift+D (`fork`) irrottaa valitun raidan kuvion, ja `detachPart` irrottaa osan kaikki linkitetyt kuviot.

Clauden tulkinta seurauksista, kehittäjän kommentti "about noin":

- Ctrl+D tekee itsenäisen kopion.
- Kuvion valinta valikosta tai Alt+vasen/oikea tuo kopion.
- Sama korjaus pitää tehdä jokaiseen toistoon erikseen. Osan sisäinen kierto toimii kuten ennen.
- 64 kuvion raja raitaa kohti tulee vastaan nopeammin.

Versiossa 0.13.0 Ctrl+D ja varaston valinta kopioivat. Linkitetty toisto säilyy erikseen nimettynä osavalikossa. Vanhojen projektien linkit säilyvät.

## Raita: soitin vai nuottikaista

**Kehittäjä:** jos raita on soitin, sovitus on helpompi. Vapaa malli taas on nopea ja miellyttävä, mutta siinä syntyy helposti sotkua. Toiveena jonkinlainen hybridi.

**Clauden ehdotus: vapaa kirjoittaessa, siisti sovittaessa.**

1. Raidalla on kotisoitin, jota uudet nuotit soittavat.
2. Raidalle voi kirjoittaa myös vieraita. Ne näkyvät kohdesoittimen värillä.
3. Sovitus näyttää soittimet. Vieraat näkyvät haamupaloina kohdesoittimen rivillä. `timelines()` kerää nuotit jo kohdesoittimen mukaan.
4. Mykistys ja soolo seuraavat soitinta kaikissa näkymissä.
5. **Siivoa** siirtää vieraat oman soittimensa raidalle.

Lisäehdotus: sarakkeella voi olla oma soitin, joka lukee sarakkeen otsikossa. Nuottikohtainen INS-numero olisi silloin oletuksena piilossa.

Toinen vaihtoehto: yksi vapaa luonnosraita ja muut raidat tiukasti yhden soittimen. Idea pitäisi aina aloittaa oikealta raidalta.

## Siivoaminen ja note off

**Kehittäjän idea:** poistettu vieras korvataan note offilla. Edellinen nuotti loppuu samassa kohdassa kuin ennen, ja syy näkyy trackerissa.

| Rivi | Ennen | Basso | SID |
| --- | --- | --- | --- |
| 000 | C-3 | C-3 | |
| 004 | G-4 SID | OFF | G-4 |
| 008 | E-3 | E-3 | OFF |

Clauden tarkennukset:

- Myös vieraan loppu tarvitsee note offin uudella raidalla, jos kotisoittimen nuotti katkaisi sen.
- Note offia ei lisätä, jos sarake oli jo hiljaa.
- **Oman keston nuotit ovat poikkeus.** Koodissa (`visitLane`) seuraava nuotti katkaisee vain nuotin, jolla ei ole omaa kestoa. Pianorullan nuotti soi vieraan yli, mutta OFF katkaisee kaikki sarakkeen äänet. Jos sarakkeessa soi tällainen nuotti, OFFia ei saa lisätä. Kirjaa silloin katkeavalle nuotille oma kesto.
- Note off osuu aina rivin alkuun, mutta vieraalla voi olla viive rivin sisällä. Katkaisu voi aikaistua lähes rivin verran. Ratkaisuja ovat viive myös note offille tai oma kesto edelliselle nuotille.
- Kohderaidalla voi jo olla nuotteja. Siivoaminen käyttää vapaata saraketta eikä korvaa mitään. Jos tilaa ei ole, kerro siitä ja jätä vieras paikalleen.

Koe: vertaa `timelines()`-tapahtumia ennen siivousta ja sen jälkeen. Alkujen, kestojen, voimakkuuksien ja kohdesoittimien pitää olla samat. Testaa trackerin nuotit, pianorullan pitkä nuotti vieraan alla ja viivästetty vieras.

## Osat ja vapaa siirtely

Osa on pystysuora siivu kaikista raidoista, mutta sovituksessa yksittäisen kuvion voi siirtää irti osastaan. Osa ei silloin enää kerro, mitä samaan aikaan soi.

Clauden ehdotus: kappale rakentuu osista, ja vapaa siirtely on lisä. Kehittäjä ei ole vielä ottanut kantaa.
