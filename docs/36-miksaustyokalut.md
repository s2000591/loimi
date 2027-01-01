# Omat miksaustyökalut

[Loimi](../README.md) · Kirjattu 1.1.2027 keskustelusta. **Ideoita, ei toteutuslupaa.** Jokaisesta kohdasta näkyy, kenen ajatus se on. Täydentää muistioita [EQ ja kompressori suoraan mikserissä](28-mikserin-integraatio.md) ja [Ennakkotieto efekteille](35-soittimen-kieli.md#ennakkotieto-efekteille).

## Kehittäjän ajatukset

- Plugineita alkaa olla tarpeeksi. Joitakin miksaustyökaluja ehkä tarvitaan.
- Uusia syntikoita ja efektejä ei ehkä tarvita. Poikkeuksia ovat yksinkertaistetut versiot, kuten Pum Mini ja Basso, tai tosihyvä idea.
- Oma kompressori ja multiband ovat osoittautuneet hyödyllisiksi juuri **visualisoinnin** takia.
- Omista työkaluista saa koota kokonaisen sarjan. Se on syy jo itsessään.
- Suurin este musiikin tekemiselle oli kunnollisen DAWin puute. Sitä estettä ei enää ole.

Kaikki tästä eteenpäin on Clauden ehdotuksia, jotka voi hylätä.

## Mitä Loimi voi tehdä, mutta irrallinen plugini ei

Loimi näkee kaikki raidat ja nuotit yhtä aikaa.

1. **Väistö nuoteista.** Basso väistää potkua kuvion nuottien perusteella. Isku tiedetään etukäteen, joten sidechain-kytkentää ja kynnyksen virittämistä ei tarvita. Pieni kokeilu, jonka kuulee heti. Sama ajatus on [ennakkotiedon](35-soittimen-kieli.md#ennakkotieto-efekteille) kohdassa 1.
2. **Päällekkäisyysnäkymä.** Näyttää, millä taajuuksilla kaksi raitaa peittää toisiaan, esimerkiksi basso ja pad 200 Hz:n paikkeilla.
3. **Vertailukappale.** Yksi näppäin vaihtaa oman kappaleen ja esikuvan välillä samalla äänekkyydellä. Esikuva ohittaa masterin efektit eikä päädy WAV-vientiin.

Kohta 1 tarvitsee nuottitiedon, jonka Loimi laskee jo nyt. Kohta 2 tarvitsee raitojen äänen analyysin, joka ei saa lukita audiosäiettä.

## Pluginisarja

Kompressori ja multiband ovat jo olemassa. Muut olisivat omia pluginejaan, eivät Loimin sisäisiä osia.

| Työkalu | Mitä näytetään |
| --- | --- |
| EQ | Spektri taustalla. Kaistaa vetäessä kuulee vain sen alueen. |
| Transienttimuokkain | Aaltomuoto, jossa isku ja runko ovat eri värisiä |
| Saturaatio | Siirtokäyrä, jolla signaali liikkuu pisteenä, ja syntyvät yläsävelet |
| Stereotyökalu | Leveys taajuuskaistoittain |
| Limitteri ja äänekkyysmittari | Vaimennus ja äänekkyys masterissa |

- **Yhteinen kuvakieli.** Vaimennus näkyy kaikissa samalla tavalla ja samalla värillä, myös Loimin mikserissä. Lukemisen oppii vain kerran.
- **Järjestys:** EQ ensin. Kompressori, multiband ja EQ ovat miksauksen perussetti, ja [mikserikokeilu](28-mikserin-integraatio.md) tarvitsee oman EQ:n joka tapauksessa.
- **Nimiehdotuksia:** Höylä (EQ), Puristin (kompressori), Hiomapaperi (saturaatio), Katto (limitteri).

## Juniper Mini

Padit, soinnut ja liidit muutamalla makrolla. Pum Minin ja Basson kanssa se riittäisi kokonaisen kappaleen luonnokseen ilman isoja syntikoita.

## Koe ennen toteutusta

Tee yksi lyhyt kappale loppuun asti, vaikka huono. Älä muuta Loimia kesken työn, ellei se kaadu. Kirjaa vain kohdat, joissa jokin oikeasti pysäytti tekemisen. Valitse ensimmäinen miksaustyökalu listan perusteella.
