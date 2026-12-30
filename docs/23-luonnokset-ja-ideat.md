# Luonnokset, projektit ja muita ideoita

[Loimi](../README.md) · Kirjattu 30.12.2026 keskustelusta. **Ei toteutuslupaa:** ideat odottavat, kunnes kehittäjä päättää ajankohdan. Jokaisen kohdan perässä lukee, kenen ajatus se on.

## Mitä kehittäjä Loimessa arvostaa

Kehittäjä 30.12.2026: tracker ja pianorulla yhdessä, ei mitään ylimääräistä, hiottu käytettävyys jossa kaikki löytyy heti ihmettelemättä, eikä tarvitse luoda uusia projekteja vaan tekemiseen pääsee heti. Tracker on nopeampi editori, pianorulla on mukava editointiin ja tuo vaihtelua. Uudet ideat punnitaan näitä vasten.

## Projekti- ja luonnosmanageri

**Kehittäjän idea:** "Joku projekti- ja luonnosmanageri olisi kiva, kun saattaa tulla paljon sellaisia saveja, missä on vaan plugini ja riffi tai pari."

**Kehittäjän päätös käynnistyksestä:** Loimi avautuu tyhjään, ja lisäksi on nappi "jatka mihin jäit" (sanamuoto "ehkä", eli kokeillaan ensin näin).

Clauden tarkennukset (ehdotuksia, voi hylätä):

- **Esikuuntelu listasta.** Tallennuksen yhteydessä renderöidään muutaman sekunnin pätkä. Listaa selatessa se soi heti, ilman että pluginit latautuvat. Luonnoksen pitää tunnistaa avaamatta.
- **Rivin tiedot automaattisesti.** Pluginien nimet, tempo, kesto ja päivämäärä, esimerkiksi "Kulmahiomakone + Pum Mini · 138 bpm · 8 tahtia". Nimeä ei tarvitse keksiä, mutta sen saa antaa.
- **Luonnos ja kappale erikseen.** Luonnos syntyy itsestään ja pysyy luonnoslistassa. Yksi näppäin ylentää sen kappaleeksi, jolla on nimi ja oma paikka.
- **Riffin tuonti.** Luonnoksen kuvio plugineineen raitana avoimeen kappaleeseen. Luonnoskasa toimii silloin omana riffikirjastona.
- **Tähti ja roskakori.** Yksi näppäin merkitsee hyvän, toinen siirtää roskakoriin. Tyhjät ja muutaman nuotin kokeilut voivat vanhentua roskakoriin itsestään. Mikään ei katoa kysymättä.
- **Ei tageja alkuun.** Riffiä tehdessä tagaaminen jää tekemättä, ja esikuuntelu hoitaa saman asian.

Koe: tee viikon aikana kymmenen luonnosta nimeämättä yhtäkään. Löytyykö kolmas niistä listasta alle kymmenessä sekunnissa pelkällä näppäimistöllä?

## Muita harkittavia asioita

Clauden ehdotuksia kehittäjän kysymykseen "mitä kaikkea Loimeen pitäisi muuta harkita". Järjestys on Clauden arvio tärkeydestä.

1. **Pluginin uudelleenlataus ilman Loimin sulkemista.** Kehittäjä testaa jatkuvasti omia, juuri käännettyjä plugineita. Yksi näppäin vapauttaa pluginin, lataa uuden version ja palauttaa tilan. Kaatuva kehitysversio ei saa viedä kappaletta mukanaan.
2. **Luonnokset automaattisesti talteen.** Koska projektia ei luoda, jokainen istunto tallentuu itsestään päivämäärällä. Liittyy yllä olevaan manageriin.
3. **Jälkikäteinen äänitys.** Loimi kuuntelee koskettimistoa koko ajan, ja yksi näppäin poimii talteen juuri soitetun. Katso [MIDI-äänitys](17-midi.md).
4. **Raidan jäädytys.** Raita renderöidään paikalleen ja plugin nukkuu, kunnes se avataan. **Kehittäjä 30.12.2026:** tämä pitää tehdä jossain vaiheessa, ehkä sitten kun tulee oikeasti tarve. Taustaa: Kulmahiomakoneen 0.11.0 raskain suodin vie kahdeksalla äänellä ison osan yhdestä ytimestä.
5. **Pianorullan rivit asteikon mukaan.** Mikrotonaalisessa kappaleessa rivit ovat virityksen askelia eivätkä 12 kosketinta. Viritysmalli on kuvattu kohdassa [Kappale ja toisto](03-kappale.md).
6. **Komentorivirenderöinti.** Kappaleen renderöinti ilman ikkunaa, jotta pluginit voi testata automaattisesti oikeassa isännässä ja mitata tuloksen.

Kohdat 1 ja 2 ovat Clauden mielestä tärkeimmät. Muut otetaan, kun tarve tulee oikeassa kappaleessa vastaan, kuten [toteutusjärjestyksen](06-vaiheet.md) vaihe 4 linjaa.
