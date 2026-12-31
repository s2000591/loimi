# Toteutusjärjestys ja hyväksymiskokeet

[Loimi](../README.md) · Vaiheen 0 [ensimmäinen Windows-koe](08-koepenkki.md) on ajettu. Keskeneräiset kokonaisuudet on jätetty avoimiksi. Siirry eteenpäin, kun edellisen vaiheen ydinkoe onnistuu.

## Versiojärjestys

| Versio | Painopiste |
| --- | --- |
| 0.3 | Mikseri, VST3-efektiketjut ja muuttuva raitamäärä |
| 0.4 | Trackerin ja pianorullan yhteiskäyttö |
| 0.5 | Automaatio |
| 0.6 | MIDI-koskettimisto ja reaaliaikainen äänitys |
| 0.7 | Audioraidat |
| **0.7.5** | **Käyttöliittymäremontti** |
| 0.8 | Mikrotonaalisuus ja kokeellisten sekvensserien integraatio |

### 0.7.5 · Käyttöliittymäremontti

Kerää versioiden 0.3–0.7 aikana havaintoja oikeiden kappaleiden tekemisestä. Korjaa työskentelyn estävät ongelmat heti. Tee laajempi uudistus, kun audioraidat ovat käytössä ja ennen 0.8:n laajennuksia.

- [ ] Kokeile samaa kappaletta trackerissa, pianorullassa ja sovituksessa. Säilytä raita, valinta ja toistokohta näkymää vaihdettaessa. Tarkista myös audioraidan ja automaation yhteiskäyttö.
- [ ] Tarkista tekstin luettavuus ja säätimien koko 17 tuuman läppärillä (1920 × 1080, 125 %). Testaa pianorullan työkalut pelkällä hiirellä.
- [ ] Pidä 34 tuuman näytöllä (1440 pikseliä korkea) VST3-ikkuna, mikseri ja editori yhtä aikaa näkyvissä. Kokeile ikkunoiden siirtoa eri skaalausten välillä.
- [ ] Testaa soittimen ja efektin lisääminen ilman ohjeita sekä trackerin näppäimistökäyttö. Katso [näyttökokeet](02-naytot.md).

Alla olevat hyväksymiskokeet on ryhmitelty työnkulun mukaan. Versiojärjestys määrittää toteutuksen ajankohdan.

## 0 · Moottorin koepenkki

- [x] Valitse yhteensopiva Tracktion Engine ja sen JUCE, lukitse tarkat commitit, kirjaa lisenssit ja toista puhdas Windows x64 -käännös. Ratkaise julkisen koodin lisensointi ennen riippuvuuksia sisältävää julkaisua.
- [ ] Avaa yksi äänilaite, yksi raita ja Muuntaja.vst3. Testaa MIDI-nuotti, sointu, nuottien vapautus ja pysäytys. Avaa ja sulje pluginin ikkuna kymmenen kertaa toiston katkeamatta.
- [x] Tallenna pluginin tila. Vaihda Hehku 70 prosenttiin, tallenna, sulje prosessi ja avaa uudestaan. Varmista palautus myös pluginin omasta ikkunasta.
- [x] Toista lyhyt kuvio ja vie WAV. Mittaa alku, kesto, kanavat, hiljaisuus ennen nuottia ja loppuhäntä. Kirjaa mahdolliset ajoitusvirheet.
- [ ] Kokeile toisella raidalla klipin vaihtoa ensimmäisen soidessa. Tarkista ettei ensimmäisen raidan pitkä ääni katkea. Päätä vasta sen jälkeen live-toiston ajastustapa.

## 1 · Ensimmäinen omaan soittoon sopiva versio

- [ ] Avaa suoraan tyhjään trackeriin. Soitinvalitsin, muutama raita, patternin pituus, riviaskeleet, nuottien kirjoitus ja kuuntelu, piste, valinta, leikepöytä ja kumoaminen.
- [ ] F5, F6, F7 ja F8. Testaa myös keskeltä käynnistys, ylittyvä nuotti ja pysäytys pedaali alhaalla.
- [ ] Raitamikseri, tavalliset insertit, stereo-master ja WAV-vienti. Ei sisäistä kanavakaistaa eikä modulaarista audioreititystä.
- [ ] Tallenna, avaa ja palauta projekti myös puuttuvalla pluginilla. Uudelleenasennuksen jälkeen vanhan tilan pitää palautua.
- [ ] Tee [ensimmäisen minuutin koe](../README.md) läppärillä. Testaa ilman hiirtä ja ilman erillistä MIDI-koskettimistoa.

## 2 · Eri työskentelytavat

- [ ] Itsenäiset patternit, odottava vaihto ja yksinkertainen sovitus. Aja [16 / 48 / 128 rivin koe](03-kappale.md).
- [ ] Pianorulla oikean napin paletilla. Editoi sohvalla pelkällä hiirellä. Varmista, että ruudukon väliin soitetut nuotit säilyvät myös edestakaisessa vaihdossa.
- [ ] Tarkista [molemmat näyttökoot](02-naytot.md) sekä VST-ikkunan ja mikserin yhtäaikainen käyttö.

## 3 · Kokonaisen kappaleen tekeminen

- [ ] Tallenna MIDIä ja audiota. Testaa äänityksen ajoitus vertailuiskua vasten, monitorointi, alun siirto ja projektin siirto toiseen hakemistoon.
- [ ] Piirrä yhden pluginin automaatio, siirrä sitä ja kuuntele sama kohta WAV-viennistä. Testaa myös efektien järjestyksen muuttaminen.
- [ ] Toteuta ensimmäinen mikrotonaalinen kokeilu. Vertaa kahden samanaikaisen sävelen taajuuksia odotettuihin arvoihin ja testaa yhteensopimaton soitin.

## 4 · Laajennukset käytön perusteella

- [ ] Ensin Pumin integraatio ja logiikkakoe (kehittäjän päätös 31.12.2026). SID-X-sarake ja Jousen ohjaustapa myöhemmin, kun Loimi on muuten jo toimiva. Tarkista [laajennusten ehdot](05-laajennukset.md) ennen omaa rajapintaa.
- [ ] Arvioi EQ-pikavalintaa tai kanavakaistaa vain, jos oikeassa projektissa toistuva tarve löytyy.

## Mitä kirjataan testistä

Ohjelmaversio ja riippuvuudet, kone, näyttö ja skaalaus, äänilaite, ajuri, näytteenottotaajuus, puskurikoko, pluginversiot, toistovaiheet, odotettu ja havaittu tulos. Erottele automaattisesti tarkistettu asia ja itse kuunneltu tai soitettu asia.

Automatisoi alusta alkaen aika- ja editointitestit. Testaa ainakin 44,1 ja 48 kHz, lohkokoot 64, 257 ja 512 sekä pitkä toisto ilman ajautumista. Oikean AudioFusen, Launchkeyn ja näyttöjen käyttötuntuma arvioidaan työpisteellä.
