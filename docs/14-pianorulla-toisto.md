# Claude · Pianorullan soittokohta ja nuottien esikuuntelu

Jatka nykyistä `claude/pianorulla`-haaraa. Lue tämä tehtävä main-haarasta. Tee muutokset vain hakemistoon `prototypes/pianorulla/`. Säilytä erillinen kokeiluohjelma, nykyinen Document-rajapinta ja hiiripaletti. Loimin puolelle jäävät raitojen ja kuvioiden valinta, ajoitus, VST3, F3, projektitiedostot ja yhteinen kumoaminen.

## 1. Näytä soittokohta

Tarjoa PianoRoll-komponentille julkinen metodi, jolle isäntä antaa viestiketjussa paikallisen ajan pulsseina (960 pulssia neljäsosassa) tai tiedon pysäytyksestä. Isäntä laskee kierron. Piirrä ohut, erottuva viiva aikaviivaimelle, nuottialueelle ja voimakkuuskaistalle. Pysäytys piilottaa viivan. Älä siirrä valintaa, muuta nuotteja tai kutsu Document::apply-toimintoa.

Lisää hiirellä kytkettävä seuranta. Älä vieritä näkymää kesken käyttäjän vedon. Kun seuranta on pois päältä, pidä näkymä paikallaan. Näytä erillisessä sovelluksessa kiertävä testikohdistin, jonka voi käynnistää ja pysäyttää hiirellä.

## 2. Välitä esikuuntelupyynnöt

Tarjoa valinnaiset kutsut esikuuntelun alulle (MIDI-sävel ja velocity) ja lopulle. Äänentoisto kuuluu Loimille. Näytä kokeiluohjelmassa pyyntö tilarivillä, jotta toiminnan voi kokeilla ilman äänilaitetta.

- Pianokoskettimen painallus sekä nuotin piirtäminen tai siirto lähettävät esikuuntelun. Ryhmää vedettäessä kuunnellaan vain tartuttua nuottia.
- Sävelen vaihtuessa lopeta vanha ennen uuden aloitusta. Pelkkä vaakasiirto ei saa käynnistää ääntä joka hiiritapahtumalla uudelleen.
- Sulje esikuuntelu vapautuksessa, myös osoittimen ollessa ikkunan ulkopuolella, sekä peruutuksessa, näkymän vaihdossa ja kohdistuksen kadotessa. Tarjoa isännälle turvallinen peruutus ennen raidan vaihtoa. Kumi, paletti, zoom ja vieritys eivät soita nuotteja.

## 3. Testaa ja dokumentoi

Käytä testissä valeisäntää, joka kirjaa kutsut. Testaa sävelen vaihto, keskeytykset, silmukan paluu alkuun sekä pysäytys. Tarkista, ettei nuotteja jää soimaan. Kokeile 1120 × 500 ja 1480 × 760 kokoja. Varmista, että alku 257 ja kesto 513 säilyvät eikä soittokohdan päivitys tee kumottavia muutoksia.

Pidä aiemmat testit vihreinä. Lisää README:hen lyhyt C++-esimerkki kytkennästä, testitulokset ja kuva. Jätä haara erilleen mainista ja kerro valmistuessa commit sekä Windows-paketin linkki.
