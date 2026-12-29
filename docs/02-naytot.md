# Näytöt ja ikkunat

[Loimi](../README.md) · Kaikki mitat ovat loogisia pikseleitä, ellei toisin mainita. Nämä ovat testattavia mitoitusehdotuksia.

| Työtila | Fyysinen näyttö | Windows | Näyttö loogisena |
| --- | --- | --- | --- |
| Sohva | 17″, 1920 × 1080 | 125 % | 1536 × 864 |
| Studio | 34″, oletus 3440 × 1440 | 100 % | 3440 × 1440 |
| Studio | sama | 125 % | 2752 × 1152 |
| Varatesti | 1920 × 1080 | 150 % | 1280 × 720 |

34 tuuman näytöstä tiedetään vasta likimääräinen korkeus. Asettelu perustuu ikkunan todelliseen sisältöalaan. Windowsin tehtäväpalkki ja kehykset vievät osansa.

## Sohva

Testaa ensin **1480 × 760** sisältöalalla. Yläosan soitto- ja tilarivi vie 56, raidan otsikot 52, alarivi 32. Jäljelle jää 620 eli 28 täyttä 22 pikselin riviä. Tavoite on 16 pikselin tasalevyinen nuottifontti ja vähintään 15 pikselin leipäteksti oletusasetuksilla. Katso numerot 0 ja 8 sekä kirjaimet B ja E oikealla näytöllä. Valittu solu erottuu reunuksella myös ilman väriä.

Esimerkkileveys 1480 = patternilista 176 + rivinumerot 56 + kuusi 200 pikselin perusraitaa + 48 vieritykseen ja reunoihin. Lisäsarakkeet saavat vähentää näkyvien raitojen määrää. Vieritys pitää valitun sarakkeen näkyvissä ja rivinumerot paikallaan.

Kun tila loppuu, piilota ensin sivulista, siirrä harvoin käytetyt toiminnot valikkoon ja salli vaakavieritys. Älä pienennä käyttäjän valitsemaa tekstiä. Ctrl+M avaa mikserin. F9–F12 siirtävät kohdistimen patternin neljänneksiin. Normaali työ onnistuu ilman koko näytön tilaa.

## Studio

Kokeile 2700 × 1060 sisältöalaa. Varaa yläpalkin alle vasemmalle 1540 leveä editori ja oikealle noin 1140 leveä alue. Oikealle mahtuvat esimerkiksi 840 × 526 kokoinen Muuntaja ja sen alle noin 400 korkea mikseri. Jakajaa voi vetää. Mittaa pluginin pyytämä koko sen omasta ikkunasta.

- Mikserin ja VST-ikkunan pitää pysyä näkyvissä ja käytettävissä yhtä aikaa, myös trackerin saadessa kohdistuksen.
- Ensimmäiseen kokeeseen riittää muistettu kelluva VST-ikkuna ja mikseripaneeli. Telakointi on myöhempi mahdollisuus.
- Jos kiinteä plugin on liian suuri, salli oma ikkuna, vieritys tai toinen näyttö. Vältä kuvan venyttämistä ja virheellisiä hiirikoordinaatteja.
- Tallennetaan työtiloihin paneelien suhteet, näkyvyys, editorien zoomit ja ikkunoiden paikat. Kappaleen avaaminen ei pakota toisen työpisteen ikkunajärjestystä.

## Skaalaustesti

Windowsin näyttökohtainen DPI on lähtötaso. Käyttöliittymän oma kerroin ja trackerin fonttikoko ovat itsenäisiä valintoja. Sovella käyttöjärjestelmän skaalausta vain kerran. Testaa erikseen JUCE-ikkuna sekä skaalautuva ja kiinteä VST3.

Siirrä soiva projekti 100 % ja 125 % näyttöjen välillä. Tarkista tekstin terävyys, osumatarkkuus säätimien nurkissa, paletin sijainti ja valintojen säilyminen. Irrota ulkoinen näyttö. Kaikkien ikkunoiden otsikot on saatava takaisin näkyviin myös yhdellä **Palauta ikkunat** -komennolla.
