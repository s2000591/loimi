# Käytettävyyskatsaus · Loimi 0.7.3

Arvio perustuu 0.7.3:n käyttöliittymäkoodiin, editoritesteihin, [0.7.3:n Windows-kuviin ja testituloksiin](https://github.com/s2000591/loimi/actions/runs/52543226436) ja alla laskettuihin mittoihin. Tämä ei ole käyttäjätesti fyysisillä näytöillä. Näppäimistön tuntuma, laiteviive, VST-ikkunoiden DPI-siirtymät ja AudioFusen kuuntelu on vielä kokeiltava oikeassa ympäristössä.

## Mitä säilyttäisin

Uusi kappale avautuu soittovalmiiseen trackeriin. Yhden patternin tekeminen ei edellytä aikajanan avaamista. Tab vaihtaa raitaa, piste poistaa nuotin paikallaan ja Ctrl+C/V toimii. Pianorullan oikean painikkeen työkalut, tilannekohtainen rullazoomaus ja vierityspalkit palvelevat sohvakäyttöä. Sovitus käyttää samoja nuotteja kuin tracker ja pianorulla. Näitä työnkulkuja kannattaa käyttää regressiotesteinä.

## Mitä muuttaisin ensin

Aloittaisin työn säilymisestä (4) ja kohteiden selkeydestä (2–3). Korjaisin samalla soittimen valinnan (1). Yhdistäisin palkkien ja hiirikäytön muutokset (5–6) näyttötilan uudistukseen.

1. **Soittimen löytäminen ja avaaminen.** Korjasin 0.7.3:ssa ladatun soittimen nimen avaamaan sen ikkunan. Oikea painike tarjoaa vaihtoa ja korvaaminen vaatii vahvistuksen. VST3-kansion rekursiivinen haku jokaisella avauksella kannattaa korvata päivitettävällä luettelolla, jossa on haku, viimeisimmät ja erikseen soittimet ja efektit. Hyväksymiskoe on avata, sulkea ja avata uudelleen sama Muuntaja vaihtamatta sitä.
2. **Käyttäjän pitää tietää mitä hän muuttaa.** Trackerin ×2 kertoo linkistä, mutta sovituksen kuvion numero ei kerro montako esiintymää muuttuu. Näytä sekä lähde että linkkien määrä, korosta muut esiintymät osoitettaessa, tarjoa Irrota samassa kohdassa. Erota toisistaan osan pituus, lähteen kierto ja sijoituksen kesto. Harmaanna trackerissa sijoituksen ulkopuolelle jäävät nuotit tai merkitse loppuraja. Testaa yksi filli kolmannella kierroksella.
3. **Väärä kohde voi hiljentää väärän äänen.** INS kertoo mikä soitin soi, mutta mikserissä lähderaidan mykistys ei mykistä toiselle soittimelle lähetettyä nuottia. Näytä solua osoitettaessa kohde ja korosta vastaavaa kanavaa mikserissä. Tarjoa erikseen koko lähdekuvion ohitus. Näytä sama soitintieto myös pianorullan nuotin tiedoissa. Nykyinen valinta tehdään trackerissa.
4. **Tiedon menetys ja palautuminen.** WAV-muokkauksilla ei ole kumoamista. Automaation kumoamishistoria on parametrikohtainen, trackerin historia tyhjenee raitarakenteen muuttuessa. Näytä Kumoa-painikkeessa seuraavan teon nimi ja käytä yhteistä historiaa vaiheittain. Älä estä koko tiedoston avaamista puuttuvan VST3:n takia. Säilytä sen tila ja tarjoa uudelleenlinkitys myös puuttuvalle WAV:lle. Poistin soitinikkunan avaamisesta automaattisen muutosmerkinnän. Tarkista vielä oikeilla soittimilla, että myös presetin tai muun sisäisen tilan vaihto aktivoi tallennuskehotteen.
5. **Sama toimintopalkki joka näkymään.** Trackerissa kolmas painike avaa tiedoston, muissa se palaa trackeriin. Vastaavasti F9 WAV, Laite ja Soitin jakavat paikan. Pidä projektitoiminnot, toisto ja näkymien valinta aina samoilla paikoilla. Tee laitteen valinnasta suora toiminto myös soitinraidalla. Näytä käytössä oleva tulo ja REC-kohde ennen äänitystä.
6. **Hiirellä työskentely loppuun asti.** Nyt monivalinta vaatii Shiftin, linkitys Ctrl-vedon ja päällekkäisten kuvioiden valinta Alt-napsautuksen. Lisää valintatyökalu, valintakehys ja oikean painikkeen valikkoon Linkitä, Tee oma kopio, Ryhmitä, Pura sekä luettelo päällekkäisistä kuvioista. Säilytä nykyiset pikanäppäimet. Aikajanan zoomaus kannattaa ankkuroida hiiren alle.

## Mitä Windows-kuvissa näkyy

- Trackerissa (1120 × 728) rivillä 006 raidan 02 keltainen 01 ohjaa Muuntajaan. Numero erottuu, mutta ”02 + VST3” voi silti näyttää siltä, että raita ei soi. Näytä valitun nuotin kohdalla pysyvästi ”02 → 01 Muuntaja”. Käytä nuolta myös väristä riippumattomana merkkinä. Soitinvalikkoon kannattaa tuoda viimeksi käytetyt soittimet ensin.
- Sovituksessa (1120 × 640) G1 näkyy kahdella raidalla. Toisella raidalla tunnus näkyy kahdesti saman sijoituksen sisällä, jolloin kierto näyttää kahdelta erilliseltä siirrettävältä kuviolta. Piirrä yhteinen ulkoreuna, vain yksi ryhmätunnus ja katkoviiva kierroksen alkuun. Painike ”Ryhmä / ke…” katkeaa jo tässä koossa. Lyhennä se muotoon ”Kuvion tiedot” tai jaa toiminnot valikkoon.
- Aikajanan alalaidassa lukee edellisen muokkauksen ”Alkurivi 65”, vaikka G1 alkaa nyt riviltä 72. Testi siirsi ryhmää lopuksi suoraan tietomallissa, joten kuva ei todista virhettä hiirellä siirrettäessä. Laske valinnan tiedot aina nykyisestä sijainnista. Näytä kohdistimen rivi ja valinnan alku erillään.
- Windowsin renderöintitesti varmisti lisäksi, että osarajan yli siirretyn ryhmän nuotti päätyi tallennuksen ja uudelleenavauksen jälkeen Muuntajalle rivillä 67. Ensimmäinen kynnysarvon ylittänyt näyte oli 402001, odotettu aloitus 402000. Tämä koe on eri projekti kuin sovituskuva.

## Näyttötila

Laskettu TrackerView- ja Arranger-komponenttien mitoista. Ikkunan sisältöalan ulkopuolinen tehtäväpalkki ja kehykset eivät sisälly lukuihin.

| Sisältöala | Täysiä trackeririvejä | Raitoja, 1 sarake | Raitoja, 2 saraketta | Sovitusraitoja |
| --- | ---: | ---: | ---: | ---: |
| 930 × 580 | 12 | 5 | 3 | 6 |
| 1120 × 728 | 19 | 6 | 4 | 9 |
| 1480 × 760 | 20 | 8 | 5 | 9 |
| 2700 × 1060 | 33 | 15 | 10 | 14 |

**17 tuumaa, 125 %.** Käytä [näyttösuunnitelman](02-naytot.md) 1480 × 760 koetta. Nyt yläosa vie 230 ja alarivit 59 pikseliä. Yksi 56 pikselin pääpalkki, 52 pikselin raitaotsikko ja 32 pikselin tilarivi jättäisivät tilaa 28 riville 22 pikselin rivikorkeudella. Tee osa- ja säätöriveistä avattavat, pidä askel, oktaavi ja toistotila saatavilla. Pidä nuottifontti vähintään 16 pikselissä. Lisää kursorille reunus värin lisäksi.

**34 tuumaa.** Mikserin sisältö on nyt 872 × 520 riippumatta näytön leveydestä. Neljän kanavan sivutus jättää leveällä näytöllä tilaa käyttämättä. Laske kanavamäärä ikkunan leveydestä, säilytä master ja muista mikserin sekä VST-ikkunoiden paikat näyttökohtaisesti. Nyt molemmat avautuvat keskelle. Testaa näyttökaapelin irrotus ja ikkunoiden palautus läppärille.

## Seuraava käytännön koe

Käynnistä tyhjä projekti. Lataa kaksi soitinta. Kirjoita ensimmäiselle yksi kuvio, vaihda joka toinen nuotti toiseen soittimeen, tee yhteisestä osasta toisto ja siihen yksi irrallinen filli. Pudota WAV toisen osan päälle. Siirrä kaksi MIDI-kuviota yhdessä. Avaa pianorulla ja mikseri, säädä efektiä, palaa sävellykseen ja tallenna. Toista sama pelkällä hiirellä. Merkitse jokainen kohta, jossa tarvitaan ohjetta tai näppäimistöä, valinta katoaa tai ääni lakkaa. Avaa tiedosto uudelleen ja vertaa vientiin.
