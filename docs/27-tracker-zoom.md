# Trackerin zoomaus ja rivien väliset nuotit

[Loimi](../README.md) · Kirjattu 30.12.2026 keskustelusta. **Ei toteutuslupaa.** Termit ovat [sanaston](25-sanasto.md) mukaisia.

## Kehittäjän idea

Trackeria voisi tarvittaessa zoomata, jos haluaa nähdä 1/16-osaa nopeammat nuotit. Ratkaistava kysymys: miten näytetään nuotti, joka alkaa esimerkiksi 1/64-osan aikaisemmin kuin trackerin rivi?

## Nykytila

Rivi on 1/16 eli 240 pulssia. Nuotti kuuluu riviin, jonka aikana se alkaa, ja viive on 0–239. Rivistä 008 1/64 etuajassa oleva nuotti näkyy siis rivillä 007 viiveellä +180. Tilde kertoo viiveestä ja +2 lisänuoteista ([Pianorulla](15-pianorulla.md)).

## Clauden ehdotus: lähin rivi ja suunta

Nuotti näytetään lähimmällä rivillä, ja merkki kertoo poikkeaman suunnan. Nuoli ylös on etuajassa ja alas myöhässä, koska aika kulkee trackerissa alaspäin. Jos poikkeama ei ole siisti nuottiarvo, näytetään pulssit, esimerkiksi ↑17.

| Rivi | Nyt | Ehdotus |
| --- | --- | --- |
| 007 | C-4 ~+180 | --- |
| 008 | --- | C-4 ↑1/64 |

- **Zoomaus ei muuta nuotteja.** Se vaihtaa vain näytettävän rivijaon: 1/16, 1/32 tai 1/64. Triolijako sopii samaan malliin.
- Kun nuotti osuu zoomatessa omalle rivilleen, merkki katoaa.
- Alkuperäiset 1/16-rivit ja niiden numerot pysyvät korostettuina. Välirivit ovat himmeämpiä.
- Jos samalle riville osuu monta peräkkäistä nuottia, näytetään ensimmäinen ja merkki, että sisällä on lisää. Merkin pitää erottua soinnun lisänuoteista.
- Rivin 0 etunuotti kuuluu kierron loppuun ja näytetään siellä. Lähimmän rivin sääntö ei toimi kuvion reunassa.
- Tasan kahden rivin puolivälissä oleva nuotti näytetään aiemmalla rivillä myöhässä.

## Mitä kirjoittaminen vaatii

Näyttäminen onnistuu nykyisellä tallennusmuodolla. Välirivien tarkkuudella kirjoittaminen vaatii ensin muutoksia, jotka näkyvät koodissa (`visitLane` ja `storeGrid`):

1. Saman 1/16-rivin sisällä peräkkäiset nuotit eivät katkaise toisiaan, koska ne tallennetaan samaan soluun.
2. Note offilla ei ole viivettä. Viiveellinen note off auttaisi myös [Siivoa-komentoa](26-raidat-ja-osat.md).

## Avoimet kysymykset

- Mitä muokkaus tekee, kun nuotti näkyy eri rivillä kuin mihin se on tallennettu? Pisteen, kopioinnin ja rivien siirron pitää koskea sitä nuottia, jonka käyttäjä näkee.
- Miten näytetään tapaus, jossa rivillä on jo nuotti ja samaan soluun osuisi myös etuajassa oleva nuotti?
- Muuttuuko riviaskel zoomatessa, vai pysyykö se samana musiikillisena pituutena?

## Koe

Piirrä pianorullassa nuotit riville 008, siitä 1/64 etuajassa ja 17 pulssia myöhässä sekä neljän 1/64-nuotin rulla. Vertaa näkymiä 1/16- ja 1/64-zoomilla. Edestakaisen zoomauksen jälkeen alkujen ja kestojen pitää olla täsmälleen samat.
