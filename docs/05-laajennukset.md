# Instrumenttien laajennukset

[Loimi](../README.md) · Suunnitteluvara myöhempiin versioihin. Tavallinen VST3 toimii ilman Loimi-kohtaista tukea.

Jatkoideat soittimen omista ohjauskomennoista, grafiikasta ja nuoteista etukäteen: [Soittimen oma kieli](35-soittimen-kieli.md).

## Yhteiset sarakkeet

Ensisijainen malli on kuvaus, jonka Loimi piirtää itse. Soitin voi tarjota valinnaisia sarakeryhmiä. Käyttäjä valitsee mitä avataan ja mille raidoille. Loimi huolehtii kohdistuksesta, pisteellä poistosta, valinnasta, kopioinnista, kumoamisesta, piirtämisestä ja skaalauksesta. Ensimmäinen kokeilu voi lukea kuvauksen paikallisesta tiedostosta ilman uutta plugin-rajapintaa.

| Kenttä | Miksi se tarvitaan |
| --- | --- |
| Kuvausversio, soittimen luokkatunniste ja pysyvä saraketunniste | Nimen tai järjestyksen muutos ei riko vanhaa kappaletta |
| Lyhyt ja pitkä nimi, yksikkö ja esitystapa | Sama arvo mahtuu läppärille ja näkyy tarkasti muokattaessa |
| Tyyppi, alue, tarkkuus ja sallitut arvot | Jatkuva luku, valinta, kytkin tai bittikenttä |
| Kohde ja laajuus | VST-parametri, MIDI tai erikseen sovittu tapahtuma, raita tai yksittäinen nuotti |
| Aikakäytös | Hetkellinen tapahtuma, pito tai sallittu interpolointi |
| Tyhjän merkitys | Ei tapahtumaa. Nolla on oikea arvo. Nollaus on erillinen komento. |

Esimerkki Muuntajan Hehkulla. Rivillä 0 on 0 %, rivillä 8 on 80 %. Lineaarinen muutos antaa rivillä 4 arvon 40 %. Pito antaa 0 %. Artikulointivalintaa ei interpoloida. Jos samaa parametria ohjaa jo automaatio, näytä lähde ja tarjoa vaihtoa. Kaksi kirjoittajaa ei saa kilpailla.

Tavallinen VST-parametri vaikuttaa yleensä koko instanssiin. Älä esitä sitä nuottikohtaisena ilman soittimen tukea. Jos kuvaus tai kohde puuttuu, säilytä tiedot, näytä sarake passiivisena ja anna nuottien toimia. Liitä vain yhteensopivaan sarakkeeseen ja kerro ohitetuista kentistä.

## Eteneminen omilla soittimilla

**Kehittäjän päätös 31.12.2026:** Pumin integraatio ja logiikkasekvensseri kokeillaan ensin. Muut soittimet tulevat myöhemmin, kun Loimi on muuten jo toimiva. Alla oleva luettelo on aiempi suunnitelma, eikä sen numerointi enää määrää järjestystä.

1. **SID-X**. Aloita ulkoisella VST3:lla ja tarkista sen todelliset parametrit. Kokeile esimerkiksi pulssinleveyttä, jos se on saatavilla. Pidä yhteisen synteesimoottorin suora käyttö erillisenä päätöksenä.
2. **Jousi** testaa jatkuvaa ohjausta ja valintoja samalla pitkällä nuotilla. Mahdollisia kohteita ovat jousen paine ja artikulaatio. Varmista ensin, mitä soitin tarjoaa.
3. **Pum** pysyy itsenäisenä. Kokeile ensin padien nimiä ja patternin vaihtoa, myöhemmin logiikkasekvensserin omia sarakkeita. Esimerkit ovat ehdotuksia, eivät luvattuja ominaisuuksia nykyisiin plugineihin.

## Kokeelliset sekvensserit

Sarakkeet ovat yksi tapa näyttää ohjaustietoa. Generaattorin ei tarvitse edetä riveissä tai toistaa kiinteää kierrosta. Varaa mahdollisuus näyttää useampi rinnakkainen tapahtumakaista yhteisessä aikajanassa. Täysin omaa editori-ikkunaa tai julkista SDK:ta ei tehdä alkuvaiheessa.

Esimerkissä Pum saa rytmit A ja B, laskee itse A XOR B:n ja näyttää tuloksen kolmannella vain luettavalla kaistalla. Riveillä 0, 4, 8 ja 12 oleva A sekä riveillä 4 ja 12 oleva B tuottavat rivit 0 ja 8. Muuta B:tä kesken toiston ja tallenna syntynyt tulos itsenäiseksi nuottipatterniksi.

### Rajaus: mitä kone saa tehdä puolesta

**Kehittäjä 31.12.2026:** euklidisten rytmien kaltaiset generaattorit automatisoivat tekemistä liikaa. Logiikkasekvensseri on rajatapaus, mutta hyväksyttävä erilaisten rytmien tutkimiseen.

Clauden tulkinta, ei kehittäjän päätös: kone saa laskea, jos käyttäjä näkee mistä tulos tulee ja voi ottaa sen omaksi kuviokseen käsin muokattavaksi. Kokeile myös eripituisia lähteitä. 16 ja 12 rivin kierrot tuottavat XOR:lla 48 rivin kokonaisuuden.

**Avoin, kehittäjä 31.12.2026: ratkaistaan myöhemmin.** Miten logiikkasekvensseri integroidaan: pysyykö logiikka Pumissa niin, että Loimi vain näyttää sen rytmit ja tallentaa tuloksen kuvioksi, vai tuleeko se Loimeen kaikkien soittimien käyttöön? Clauden alustava ehdotus on ensimmäinen vaihtoehto. Älä toteuta kumpaakaan ennen päätöstä.

Myöhemmän kokeen on ratkaistava seuraavat asiat.

- Yhteinen aika, tempo, alku, pysäytys, hyppy ja loopin rajakohta. Lähde voi ilmoittaa, vaatiiko hyppy uudelleenkäynnistyksen tai aiemman tilan laskemisen.
- Reaaliaikainen ja offline-toisto saavat saman aikavälin. Tapahtumat kulkevat aikaleimattuina. Estä kehät ja rajaa yhden lohkon tapahtumamäärä.
- Tallenna satunnaissiemen ja tarvittava tila, jos generaattori tukee sitä. Muuten tallenna toteutuneet tapahtumat ennen täsmällistä uusintaa. Älä tuplaa kuultavaa tulosta tallennusta toistettaessa.
- Erota nuottien ja ohjaustietojen välitys audiosta. Koko koe tehdään tavallisella raitamikserillä.
