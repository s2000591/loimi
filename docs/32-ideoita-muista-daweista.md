# Ideoita muista DAWeista

[Loimi](../README.md) · Kirjattu 31.12.2026 keskustelusta. **Ei toteutuslupaa:** ideat odottavat, kunnes kehittäjä päättää ajankohdan. Termit ovat [sanaston](25-sanasto.md) mukaisia.

Kehittäjä pyysi käymään läpi uusia DAWeja, joissa on trackeri ja pianorulla, ja miettimään, mitä niistä voisi ottaa Loimeen. Alla olevat ideat ja niiden tarkennukset ovat **Clauden ehdotuksia**, ellei toisin sanota. Havainnot perustuvat ohjeisiin, lähdekoodiin ja kuvakaappauksiin. Ohjelmia ei ole kokeiltu.

## Nuotin kesto näkyviin trackerissa

**Kehittäjä 31.12.2026:** "hyvä idea, en tullut edes ajatelleeksi".

Pianorullassa piirretyllä nuotilla on oma kesto, mutta trackerissa se näkyy vain alarivillä, kun solu on valittuna. Muuten näyttää siltä, että nuotti soi seuraavaan merkintään asti.

### 1. Kestoviiva

Ohut viiva nuotista siihen riviin, jolla ääni loppuu. Näin tekevät LYNX SHARE ja RollCoder.

- Pelkkää piirtämistä. Tallennusmuoto, toisto ja nuotit eivät muutu.
- Väri tulee soivasta soittimesta, joten vieras erottuu kotisoittimesta.
- Viiva loppuu kesken rivin, jos nuottikin loppuu.
- Viiva päättyy kierron tai osan reunaan kuten toistokin.
- Avoin: jos solussa on useita säveliä, näytetäänkö pisin vai seuraava loppuva?
- Avoin: näytetäänkö viiva myös nuotille, jolla ei ole omaa kestoa?

### 2. Himmeä OFF nuotin lopussa

| Rivi | Nyt | Ehdotus |
| --- | --- | --- |
| 000 | C-4 | C-4 |
| 001 | --- | --- |
| 002 | --- | --- |
| 003 | --- | OFF (himmeä) |

- Himmeä OFF on nuotin loppukohta eikä erillinen merkintä. Sen siirtäminen muuttaa nuotin kestoa myös pianorullassa. MorningDAW toimii näin.
- Sen pitää erottua kirjoitetusta OFFista, joka katkaisee kaikki sarakkeen äänet.
- Tarkka loppukohta vaatii viiveen myös OFFille. Nyt OFF osuu aina rivin alkuun. Samaa viivettä tarvitsevat [Siivoa-komento](26-raidat-ja-osat.md) ja [välirivien kirjoittaminen](27-tracker-zoom.md). LYNX SHAREn trackerissa OFFilla on oma viive.

**Järjestys:** ensin pelkkä kestoviiva. Vasta käytön jälkeen päätetään, tarvitaanko himmeää OFFia lainkaan.

**Koe:** piirrä pianorullassa bassokuvio, jossa on lyhyitä, pitkiä ja kesken rivin loppuvia nuotteja. Näkeekö trackerista ilman kohdistimen siirtämistä, missä on taukoja? Häiritseekö viiva nuottien lukemista, kun raidalla on neljä saraketta?

## Muut ideat

- **Alarivin ohje seuraa kohdistinta.** Alarivillä on nyt aina samat neljä vihjettä. Nuottisarakkeessa se voisi näyttää nuottinäppäimet ja voimakkuudessa luvut. Ctrlin ollessa pohjassa näkyisivät vain Ctrl-komennot. Mallina NootTracker ja Blokkily. Pieni työ.
- **Rivitiheys ei koske nuotteihin.** Sama periaate kuin [trackerin zoomauksessa](27-tracker-zoom.md). MorningDAW:ssa se on jo käytössä, joten malli toimii muuallakin.
- **Muunnelma, joka muistaa vain erot.** Kolmas tapa linkitetyn toiston ja itsenäisen kopion väliin: korjaus alkuperäiseen kuvioon kuuluu muunnelmissa, mutta oma filli säilyy. Perityt nuotit näkyvät himmeinä ja poistetut yliviivattuina. Mallina NootTracker. Liittyy [kuvion versioihin A/B/C](23-luonnokset-ja-ideat.md), joista päätetään myöhemmin. Varastosta otetaan silti aina kopio.
- **Jälkikäteinen äänitys.** On jo [idealistalla](23-luonnokset-ja-ideat.md). NootTracker ja Gridline tekevät saman, Gridline muistaa viimeiset kymmenen minuuttia.
- **Kaatunut plugini omaan prosessiin.** NootTracker siirtää vain kaatuneen pluginin erilleen, muut pysyvät samassa prosessissa. Liittyy [pluginin uudelleenlataukseen](23-luonnokset-ja-ideat.md).

## Mitä jätetään pois

- **Pystysuuntainen pianorulla trackerin vieressä** (RollCoder). **Kehittäjä 31.12.2026:** "pystyrulla on kyllä outo". Pidetään vaakasuuntainen rulla.
- Kaikki editorit yhtä aikaa näkyvissä (Blokkily, Dawling). Jokainen näkymä jää ahtaaksi.
- Komentokoodit kuten G01. [Kuvioautomaatio](24-kuvioautomaatio.md) nimetyillä säätimillä on Loimessa selkeämpi suunta.

## Lähteet

[LYNX SHARE](https://github.com/Ka1-S/LYNX-SHARE) (AGPL-3.0) · [NootTracker](https://github.com/idrinktea/noot-tracker) (Apache-2.0) · [Gridline](https://github.com/lolitemaultes/Gridline) (GPL-3.0) · [Blokkily](https://github.com/andrewfader/blokkily) (oma rajoittava lisenssi) · [MorningDAW](https://edu.morningdewmedia.com/pages/morningdaw/manual/#tracker) (suljettu) · [RollCoder](https://rollcoder.app/) (suljettu alfa) · [Dawling](https://dawling.net/) (suljettu)

Näistä otetaan ideoita, ei koodia. Koodin lainaaminen pitää tarkistaa erikseen [lisenssiohjeen](07-lisenssit.md) mukaan.
