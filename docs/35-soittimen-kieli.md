# Soittimen oma kieli ja nuotit etukäteen

[Loimi](../README.md) · Kirjattu 31.12.2026 keskustelusta. **Ideoita, ei toteutuslupaa.** Jokaisesta kohdasta näkyy, kenen ajatus se on. Täydentää muistiota [Instrumenttien laajennukset](05-laajennukset.md).

## Kehittäjän ideat

1. **Soittimen omat ohjauskomennot.** Esimerkiksi viulupluginin tulkinnan ohjaus tai kissasyntikan vokaalit ja omat komennot, ettei olla sidottu tylsiin automaatioraitoihin ja epämääräisiin MIDI-komentoihin.
2. **Pluginin oma raita**, jossa voi pyöriä mitä vain plugini tarvitsee.
3. **Pluginin oma grafiikka** raidalla.
4. **Nuotit etukäteen.** Esimerkiksi viulisti saa koko kappaleen nuotit pohdittavaksi eikä soita sokkona.
5. **Sama ennakkotieto miksausplugineille.** Kysymys: auttaisiko noin 100 ms:n viive?

Koneen itsenäistä tekemistä rajaa [aiempi linjaus](05-laajennukset.md): generaattorit ovat helposti liikaa. Soluautomaatti on kehittäjästä harmaalla alueella.

Kaikki tästä eteenpäin on Clauden tarkennuksia ja ehdotuksia, jotka voi hylätä.

## Kieli soluissa

Soitin kertoo sanansa, ja Loimi näyttää, ehdottaa, kopioi ja kumoaa ne.

```
     VIULU             KISSA
00   D-4 veto  p       A-3 mi
01   ... |     <       ... a
02   ... |     <       ... a~
03   E-4 sido  f       ... u
04   ... vib+          --- kehrää
05   G-4 näppäys       C-4 sähähdys
```

| Laji | Esimerkkejä |
| --- | --- |
| Nuotin ominaisuus | veto, työntö, sidottu, aloituskonsonantti |
| Matka kahden kohdan välillä | crescendo, vibraton syveneminen, liuku a:sta u:hun. Soitin päättää välin muodon. |
| Tapahtuma ilman nuottia | kehräys, sähähdys, jousen nosto, hengitys |

- Kohdista sana oikealle nuotille. Tavallinen VST-parametri vaikuttaa yleensä koko soittimeen, joten duetossa molemmat kissat muuttuisivat.
- Suunnittele tallennus yhdessä [kuvioautomaation](24-kuvioautomaatio.md) kanssa. Nuottisolussa ei ole nyt paikkaa näille arvoille.
- Soitin ilman omaa kieltä toimii kuten ennen. Jos plugini puuttuu, sanat säilyvät ja näkyvät tekstinä.

## Grafiikka

**Plugini piirtää, Loimi hoitaa hiiren ja näppäimet.** Loimi antaa alueen, rivivälin ja sisällön. Plugini palauttaa piirto-ohjeita eikä valmista kuvaa, jotta jälki pysyy terävänä eri skaalauksilla ja zoomatessa.

- Viulu: nauha, jossa paksuus on jousen paine ja reunan aaltoilu vibrato.
- Kissa: suu, joka avautuu vokaalin mukaan.
- SID: aaltomuoto pikkukuvana ja pulssinleveys palkkina.
- Pianorullassa nuotti itse voi olla kuva, joka paisuu tai vaihtaa väriä.

Sana on aina näkyvissä tai yhden näppäimen päässä. Ilman pluginin grafiikkaa näytetään teksti.

## Pluginin oma raita ja sisältö

Käytä tätä vain, jos sanat eivät riitä. Loimi omistaa raidan, sijoitukset, ajan, tallennuksen ja kumouksen. Plugini omistaa sisällön merkityksen ja säännöt. Kuviossa on nuottien sijaan suljettu paketti, jota Loimi kopioi ja siirtää ymmärtämättä sitä.

1. Sama riviväli tuottaa aina saman vastauksen. Hypyt, kierto ja WAV-vienti toimivat sen varassa.
2. Aidosti arvaamaton sisältö merkitään eläväksi ja otetaan talteen nauhoittamalla.
3. Tuloksen voi jäädyttää tavalliseksi kuvioksi. Jos plugini puuttuu, viimeisin tulos säilyy nuotteina.

Kevyt ensimmäinen koe: plugini lähettää nuotteja ulos, Loimi näyttää ne ja ottaa ne talteen. Muokkaus tapahtuu pluginin ikkunassa. Tämä on yksi vaihtoehto myös logiikkasekvensserille, jonka integraatio on yhä auki.

## Nuotit etukäteen

Loimi laskee kappaleen tapahtumat valmiiksi jo nyt. Ne annettaisiin soittimelle ennen toistoa ja muutosten jälkeen uudelleen. Viulu voisi jakaa jousen, valita kielet ja asemat, rakentaa fraasin kaaren ja soittaa saman kuvion eri tavalla eri osissa.

- **Tyhjä solu tarkoittaa "päätä itse".** Käyttäjän sana voittaa aina.
- **Suunnitelma näkyy.** Soittimen omat valinnat ovat himmeinä, käyttäjän kirkkaina. Valinnan voi lukita.
- **Otot.** Sama otto soi aina samalla tavalla. Käyttäjä voi pyytää uuden.
- **Livesoitto on sokeaa** ja tarvitsee yksinkertaisemman soittotavan.
- Suunnittelu tehdään audioketjun ulkopuolella. Kesken oleva suunnitelma ei saa pysäyttää toistoa.
- Myöhemmin soitin voisi nähdä muidenkin raitojen nuotit, jolloin kaksi kissaa voisi vastata toisilleen.

## Ennakkotieto efekteille

1. **Nuotit etukäteen.** Kompressori voi väistää basaria ilman sidechain-kytkentää ja kaiku vaimentaa häntänsä ennen taukoa. Samalla voi näyttää, missä kahden raidan nuotit osuvat päällekkäin.
2. **Kaksi kierrosta WAV-viennissä.** Ensimmäisellä plugini kuuntelee koko kappaleen, toisella se käsittelee sen.
3. **Ääni etukäteen toistossa.** Raitoja renderöidään taustalla. Iso työ, joka jakaa koneistoa raidan jäädytyksen kanssa. Tieto vanhenee säätöä käännettäessä, eikä vapaasti juokseva syntikka toistu täsmälleen samana.

### Entä 100 ms:n viive?

138 bpm:n tempossa se on suunnilleen yksi rivi (1/16-osa, 109 ms). Se riittää limitteriin, kompressoriin, bassojen erotteluun ja lineaarivaiheiseen EQ:hun. Se ei riitä fraasiin, dropiin eikä kokonaistasoon. Viive häiritsee livesoittoa, tekee säätimistä hitaita ja kertyy peräkkäisissä plugineissa.

Ehdotus: nuotit ilman viivettä ja ääni pienellä viiveellä, noin 5–20 ms silloin kun se riittää. Lisäksi tilat **soitan / miksaan**: soittaessa raskaat pluginit ohitetaan tai kevennetään. Loimi voisi vaihtaa tilan itse, kun äänitys alkaa.

## Pluginformaatit

Tilanne 31.12.2026. Haussa ei löytynyt formaattia, joka antaisi koko kappaleen nuotit etukäteen. Katsaus ei ollut tyhjentävä.

- [CLAP](https://github.com/free-audio/clap) 1.2.11: nuottikohtainen modulaatio ja omat laajennukset. Luonnoksina pieni käyrä isännän näytettäväksi ja viritys. Ennakkonuotteja ei ole edes luonnoksissa.
- [ARA](https://en.wikipedia.org/wiki/Audio_Random_Access): koko äänidata etukäteen, mutta valmiille äänitteille, ei soittavalle syntikalle.

Ehdotus: oma pieni ja versioitu laajennus, joka ei riipu formaatista. Aluksi se kulkee VST3:n rinnalla. Nimet ja rakenne CLAPin tapaan. Selvitä ennen CLAPiin siirtymistä, voiko Tracktion isännöidä sitä. Arvioi myös, miten laajennus vaikuttaa suljettujen pluginien ja GPL-isännän [lisensointiin](07-lisenssit.md).

## Kokeilujärjestys

**Kehittäjän päätös 31.12.2026:** ensin Pumin integraatio ja logiikkasekvensseri. Tämän muistion muut ideat jäävät myöhempään kehitysvaiheeseen, kun Loimi on muuten jo toimiva. Pumin [integraatiotapa](05-laajennukset.md) on yhä avoin ja päätetään ennen toteutusta.

Clauden ehdotus myöhemmän vaiheen järjestykseksi:

1. Kissan vokaalit soluissa ja nuottikohtaisesti perille. Virheen kuulee heti, ja kieli on pieni.
2. Kissan suu grafiikkana samasta tiedosta.
3. Nuotit etukäteen viululle: ensin vain nuotin pituus ja seuraava nuotti, sitten fraasi.
4. Sama tieto yhdelle efektille, sitten kahden kierroksen vienti.
