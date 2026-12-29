# Lisenssit ja jakelu

[Loimi](../README.md) · Suunnittelumuistio 29.12.2026. Julkaisulisenssiä ei ole valittu. Tämä on käytännön tarkistuslista, ei oikeudellinen lausunto.

## Käyttötapa ratkaisee

| Tilanne | Käytännön vaikutus avoimilla GPLv3- ja AGPLv3-ehdoilla |
| --- | --- |
| Rakennan ja muokkaan Loimia omalla koneellani omaan paikalliseen käyttöön | Pelkkä paikallinen käyttö ei edellytä lähdekoodin julkaisemista. |
| Annan asennuspaketin yhdelle kaverille | Myös ilmainen kopio on jakelua. Helppo tapa on antaa samalla lisenssit, ilmoitukset ja täsmälleen vastaavat lähdekoodit rakennusohjeineen ja tarvittavine skripteineen. Vastaanottaja saa jakaa edelleen ehtojen mukaan. |
| Laitan ladattavan EXE:n julkisesti saataville | Tarjoa vastaava lähde yhtä helposti samassa paikassa ilman lisämaksua. Tee tarkistus myös julkisille CI-artefakteille. Pelkkä uusimman main-haaran linkki ei takaa vastaavuutta. |
| Julkaisen pelkkää lähdekoodia | Huolehdi jo silloin mukana jaettavan vieraan koodin ehdoista, ilmoituksista, muutosten merkinnästä ja yhteensopivasta lisenssistä. |
| Joku myy GPL-ohjelman kopioita | Kaupallinen käyttö on sallittua. Jakeluehtoja pitää silti noudattaa. Sama pätee omaan myyntiin. |
| Tarjoan muokattua AGPL-ohjelmaa verkon kautta | Jos käyttäjät ovat ohjelman kanssa vuorovaikutuksessa etänä, tarkista AGPLv3 §13:n lähdekooditarjous. Paikallinen työpöytäkäyttö ei itsessään ole tätä. |

Oman musiikin tavallinen WAV-vienti ei ole ohjelmakopion jakamista. Äänitteiden ja muiden sisältöjen käyttöoikeudet ovat erillinen asia.

## Ehdotus Loimille

Pidä tekninen kokeilu ensisijaisesti omassa käytössä. Repo on suunnitteluhetkellä julkinen. Jos myöhemmin halutaan pitää myös toteutus yksityisenä, valitse sille yksityinen sijainti ennen koodin lähettämistä. Näkyvyys ja avoimen lähdekoodin lisenssi ovat eri päätöksiä.

Jos päädytään avoimeen julkaisuun, ensisijainen ehdotus omalle koodille on **GPL-3.0-or-later**. Vaihtoehto on **AGPL-3.0-only**, jos halutaan verkkoehto myös itsenäisesti käytettäville omille osille. Päätös tehdään valittujen riippuvuusversioiden perusteella.

- [Tracktion Engine](https://github.com/Tracktion/tracktion_engine/blob/develop/LICENSE.md) tarjoaa GPLv3:n tai uudemman sekä erillisen kaupallisen vaihtoehdon.
- [JUCE](https://github.com/juce-framework/JUCE/blob/master/LICENSE.md) tarjoaa moduuleille AGPLv3:n tai erilliset JUCE-ehdot. Tarkista nimenomaan moottorin mukana valittava versio.
- GPLv3 §13 ja AGPLv3 §13 sallivat yhdistämisen. Osien omat ehdot säilyvät, ja AGPL:n verkkoehto ulottuu yhdistelmään. Pelkkä GPL-merkintä koko jakelupaketissa ei kuvaa tätä riittävästi.
- Tarkista erikseen muut mukana toimitettavat osat, kuten SDK:t, koodekit, fontit, grafiikka ja mahdollinen SID-X-moottori. Älä liitä ulkopuolisia VST-binäärejä pakettiin. Arvioi ladattavien pluginien ja mahdollisten Loimi-kohtaisten moduulien suhde isäntään erikseen ennen jakelua.

## Ennen ensimmäistä jakelua

1. Lukitse riippuvuuksien versiot ja kerää lisenssitekstit sekä tekijäilmoitukset. Tarkista myös alirepot ja oman koodin alkuperä.
2. Päätä oman koodin lisenssi, lisää sen koko teksti sekä osakohtaiset tiedot. Pidä vieraan koodin alkuperäiset ilmoitukset.
3. Tee samasta versiosta lähdepaketti, johon sisältyy tarvittava vastaava lähdekoodi riippuvuuksineen, muutoksineen ja rakennusskripteineen. Testaa käännös puhtaalla koneella.
4. Tarkista, mitä lähdekoodia ja binäärejä yleisö todellisuudessa voi ladata. Älä julkaise omia kappaleita, testisampleja tai yksityisiä plugineja vahingossa.

Lisenssitekstit: [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html) §§ 0, 2, 4–6, 13 ja [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html) §§ 2, 4–6, 13.
