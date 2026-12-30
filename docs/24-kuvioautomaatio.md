# Kuvioautomaatio

[Loimi](../README.md) · Kirjattu 30.12.2026 keskustelusta. **Ei toteutuslupaa:** ideat odottavat, kunnes kehittäjä päättää ajankohdan. Jokaisesta kohdasta näkee, kenen ajatus se on.

## Lähtötilanne

[Nykyinen automaatio](16-automaatio.md) (0.5.0) on kappaletasoa: käyrä kulkee koko kappaleen aikajanalla, pisteet yhdistyvät suorilla ja viimeinen arvo jää voimaan. Kuviokohtaiset käyrät ja kaarevuus on siellä jätetty myöhemmiksi kokeiluiksi. Tämä muistio koskee niitä.

## Kehittäjän linjaukset

- **Automaatio kuuluu kuvioon, ainakin aluksi.** Kappaleautomaatiota voi harkita myöhemmin, jos sitä tarvitaan. Keskustelussa ei huomattu, että kappaletason käyrät ovat jo olemassa. Katso avoimet kysymykset.
- **Liuku kahden arvon välillä** kuten Impulse Trackerissa. Kätevä moneen.
- **Liu'un käyrää voi muuttaa.**
- **Vapaasti piirrettävät käyrät** olisivat myös kivat.
- **Kuvion lopussa säädin palaa lähtöarvoon.**
- **Soivat hännät ratkaistaan myöhemmin.** Paluu lähtöarvoon voi muuttaa sointia kesken pitkän nuotin tai kaiun.
- **Kaksi käyrää samalla säätimellä ratkaistaan myöhemmin.** Kuvio- ja kappalekäyrän suhdetta ei ole päätetty. Vaihtoehdot ovat avoimissa kysymyksissä.

## Clauden tarkennukset

Ehdotuksia, voi hylätä.

### Yksi data, kaksi näkymää

Automaatio on pisteitä ja niiden välisiä kaaria. Pianorullassa se näkyy käyränä nuottien alla, trackerissa sarakkeena. Kumpikin muokkaa samoja pisteitä.

### Tracker

- Maalaa alue ja paina Alt+K: alueen päihin jäävät pisteet ja väliin liuku. Näppäin on ehdotus, tarkista päällekkäisyydet [trackerin näppäimistä](09-tracker.md).
- Välirivit näkyvät himmeinä laskettuina arvoina. Ne eivät ole tallennettua dataa. Kun päätepistettä muuttaa, välirivit seuraavat.
- Himmeän arvon päälle kirjoittaminen luo uuden pisteen.
- Yksi näppäin kiertää liu'un muotoa, ja pieni merkki liu'un alussa näyttää sen.

### Liu'un muodot

| Muoto | Käyttö |
| --- | --- |
| Suora | Oletus |
| Kiihtyvä | Nousu ennen iskua |
| Hidastuva | Laskeva häntä |
| S-käyrä | Huomaamaton siirtymä |
| Porras | Arvo pysyy seuraavaan pisteeseen asti, chip-tyyliset hypyt |

Välille tallennetaan muoto ja kaarevuuden määrä. Hiirellä viivaa taivutetaan vetämällä pisteiden välistä, ja kaksoisnapsautus palauttaa suoran. Ei erillisiä bezier-kahvoja. Liuku soi pehmeästi eikä rivi kerrallaan.

Vapaasti piirretty veto harvennetaan pisteiksi, kun hiiri nousee, jotta sitä voi muokata myös trackerissa.

### Paluu lähtöarvoon

- Lähtöarvo on säätimen oma arvo ilman automaatiota, ei käyrän ensimmäinen piste. **Tämä on Clauden tulkinta.**
- Paluussa on muutaman millisekunnin pehmennys naksahduksen estämiseksi.
- Nupin kääntäminen muuttaa lähtöarvoa. Automaation nauhoitus kytketään päälle erikseen.
- Lähtöarvo näkyy ohuena katkoviivana käyrän takana.
- Kuvio kuulostaa aina samalta edellisestä kuviosta riippumatta. Keskeltä soitettaessa ei tarvitse etsiä aiempia arvoja.
- Mahdollinen lisä: viimeisen pisteen **pidä**-merkintä jatkaa arvoa seuraavaan kuvioon. Ei ensimmäiseen versioon.

### Mitä näytetään

Automaatiosaraketta ei ole ennen kuin sitä tarvitaan. Käännä pluginin säädintä ja paina yhtä näppäintä, jolloin juuri se parametri ilmestyy raidalle. Oletuksena näkyy viimeksi käytetty, ja muista kertoo pieni merkki.

### Myöhempiä ajatuksia

- **Oma kierto.** Käyrällä voi olla kuviosta poikkeava pituus. Esimerkiksi 48 rivin käyrä 64 rivin kuviossa saa bassolinjan elämään. Ratkaistava: alkaako kierto alusta aina kuvion alussa, kuten paluu lähtöarvoon edellyttäisi, vai jatkuuko se kuvion toistojen yli.
- **Nuottien välinen liuku samoilla muodoilla.** Hyötyä 303-tyylisessä bassossa ja mikrotonaalisessa musiikissa. Vaatii tuen soittimelta.

## Avoimet kysymykset

1. **Kuvio- ja kappalekäyrä samassa säätimessä.** Kehittäjä 30.12.2026: ratkaistaan myöhemmin. [Laajennusten](05-laajennukset.md) sääntö on, ettei kaksi kirjoittajaa saa kilpailla. Clauden ehdotus yksinkertaisimmaksi aluksi: säätimellä on joko kuvio- tai kappalekäyrä, ja Loimi tarjoaa vaihtoa. Clauden ehdotus myöhemmäksi: kappalekäyrä siirtää kuviokäyrän arvoja, jolloin pitkä nousu avaa koko pulputusta. Nykyiset kappalekäyrät ovat absoluuttisia arvoja, joten tämä olisi uusi tila eikä saa muuttaa vanhojen projektien sointia.
2. **Soivat hännät** kuvion vaihtuessa.
3. **Linkitetyt osat.** Seuraako käyrä kaikkia saman kuvion sijoituksia kuten nuotit? Clauden oletus on kyllä.

## Koe

Tee 64 rivin bassokuvio, jossa suotimen avaus kiihtyy riviltä 0 riville 48. Tee se kerran trackerissa pelkällä näppäimistöllä ja kerran pianorullassa pelkällä hiirellä. Muuta sitten loppuarvoa. Molemmissa näkymissä pitää olla sama käyrä, ja seuraavan kuvion pitää alkaa säätimen omasta arvosta myös keskeltä soitettaessa.
