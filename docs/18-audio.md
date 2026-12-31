# Audioraidat 0.7.0

Avaa tyhjällä raidalla **F9 WAV** tai pudota mono- tai stereo-WAV trackerin halutulle riville. Soitinraidalla F9 tarjoaa uuden raidan tai laiteasetukset. F2 palaa trackeriin. WAV-otsikko avaa raidan klipit uudelleen.

## Klipin muokkaus

Yläreunan aikajana näyttää raidan klipit, tahtiviivat ja keltaisen sijoitusmerkin. Napsautus asettaa merkin riville. Shift ohittaa ruudukon. Valitse päällekkäisistä äänistä haluamasi Klippi-valikosta. Kohdista siirtää klipin alkuhetken merkkiin, Kopioi luo siihen uuden esiintymän. Molemmat käyttävät samaa lähdettä.

Vedä alemmassa aaltomuodossa alue. Kuuntele kierrättää kohtaa koko miksauksessa, F8 pysäyttää. Rajaa säilyttää alueen alkuperäisessä paikassa. Palauta avaa koko lähteen. Häivytys asettaa yhtä pitkän alku- ja loppuhäivytyksen. Voimakkuuspainikkeet muuttavat valittua klippiä ennen raidan efektejä. Poista irrottaa klipin projektista ja säilyttää tiedoston. Klippieditoinnissa ei vielä ole kumoamista.

F5 soittaa kappaleen alusta viimeiseen klippiin tai sovituksen loppuun. F6 kierrättää trackerissa valittua osaa. Audio on sidottu absoluuttiseen aikaan. Tempon vaihtaminen ei venytä klippejä. Kokonaisten osien siirrot ja kopiot käsittelevät WAV-alueet mukana. Katso [sovitus](19-sovitus.md). F4 avaa automaation ja Ctrl+M mikserin.

## Äänittäminen

1. Avaa Laitteet ja aktivoi halutut äänitulot. Kuuntele suoraan äänikortilta. Ohjelmallinen läpikuuntelu on pois päältä.
2. Valitse Tulo-valikosta tarvittaessa mono tai stereo. Se vaihtaa laitteen tulokanavien ryhmittelyä. Avaa valikko uudelleen ja valitse kanava tai pari.
3. Napsauta aloituskohta. REC tai Ctrl+R käynnistää äänityksen samalla kun kappale soi. F8 tai Ctrl+R lopettaa, Esc peruu. Äänitys voi jatkua viimeisen patternin yli. Uusi otto tulee vanhojen päälle.
4. Tallenna projekti. WAV-lähteet ovat erillisiä tiedostoja, joihin projekti viittaa täydellä polulla. Äänitys käyttää Tracktionin työprojektin kansiota, uudessa projektissa tavallisesti Musiikki/Loimi. Tallenna nimellä ei kopioi lähteitä. Pidä ne mukana varmuuskopioissa.

## Testit

Windowsin editoritesti tuo Muuntajalla renderöidyn WAV-tiedoston, rajaa alusta 50 ms, siirtää klipin kohtaan 8,25 s ja vaihtaa tempoa. Se avaa toiseen kansioon tallennetun projektin, mittaa ensimmäisen äänen ja viennin keston sekä tarkistaa mykistyksen. Fyysisen tulon toiminta ja ajurin viive vaativat laitetestin.
