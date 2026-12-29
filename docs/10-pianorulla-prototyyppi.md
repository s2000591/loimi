# Rinnakkaistehtävä · Pianorulla hiirellä

Tee Loimiin erillinen JUCE-pianorullaprototyyppi haaralla `claude/pianorulla`. Tavoite on, että sohvalla voi tehdä ja muokata sointukuvion kokonaan hiirellä. Näppäimistö saa olla pöydällä koskemattomana.

## Työnjako

- Aloita Loimin main-haarasta. Pidä muutokset hakemistossa `prototypes/pianorulla/`, mukaan lukien omat CMake-tiedostot, kokeilusovellus, käyttöohje ja testit. Käytä Loimin lukitsemaa JUCEa hakemistosta `../../vendor/tracktion_engine/modules/juce`. Juuren Dependencies.ps1 hakee sen. Käytä C++20:tä ja Loimin GPL-3.0-or-later-lisenssiä.
- Toteuta upotettava juce::Component ja ohut itsenäinen esikatseluohjelma. Pidä esimerkkidata muistissa. Jätä pääohjelma, tracker, soiva moottori, projektitiedostot ja nykyinen Windows-koonti ennalleen.
- Käytä pieniä nuottitietueita, esimerkiksi pysyvä id, alku ja kesto kokonaislukupulsseina (960 per neljäsosa), MIDI-sävel ja velocity. Erota näkymä datasta. Välitä valmistunut muutos yhtenä kumottavana toimenpiteenä. Prototyypin tietue ei lukitse lopullista projektimallia.

## Kokeiltava työnkulku

1. Oikea painallus avaa paletin kursorin viereen, myös ikkunan nurkissa. Valinta, kynä ja kumi riittävät. Valittu työkalu säilyy ja näkyy.
2. Piirrä kolme päällekkäistä nuottia. Venytä keskimmäistä kummasta tahansa reunasta. Siirrä valittua joukkoa ja tee siitä kopio ilman muunnosnäppäimiä.
3. Muuta voimakkuutta omalla kaistalla. Kokeile ruudukkoa ja vapaata ajoitusta. Zoomaa ja vieritä molempiin suuntiin. Tarjoa hiirelle kumoa ja tee uudelleen.
4. Näytä myös lyhyt nuotti, jonka alku on 257 ja kesto 513 pulssia. Ruudukon vaihto tai zoomaus ei saa muuttaa ajoitusta. Kopioi nuotti neljäsosan päähän ja varmista alku 1217, kesto 513.
5. Tarkista käyttö 1480 × 760 ja 2700 × 1060 loogisella pikselillä. Kokeile Windowsissa 125 % skaalausta, jos mahdollista. Ulkoasua voidaan hioa myöhemmin.

Palauta erillisellä haaralla käännösohje, kuva prototyypistä, testitulokset ja avoimet kysymykset. Pidä haara erillään mainista yhteistä tarkistusta varten. Äänentoisto, VST3, tallennus ja lopullinen F3-integraatio tehdään myöhemmin.
