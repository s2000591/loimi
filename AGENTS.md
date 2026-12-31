# Loimen versiot

- Kirjaa käyttäjälle näkyvät muutokset suomeksi tiedoston [CHANGELOG.md](CHANGELOG.md) kohtaan **Seuraava versio** samalla kun teet muutoksen. Käytä [sanaston](docs/25-sanasto.md) termejä.
- Kun versionumero vaihtuu, siirrä kertyneet merkinnät uuden version otsikon alle uusimmaksi ja jätä **Seuraava versio** valmiiksi seuraavia muutoksia varten. Jos version otsikko on jo olemassa, täydennä sitä.
- Kerro erityisesti muuttuneista näppäimistä, oletuksista ja projektien yhteensopivuudesta. Päivitä README-tiedoston versionumero ja lyhyt yhteenveto sekä tarvittaessa ohjelman F1-ohje.

# Uuden koodin rakenne

Skriptejä ei tehdä nyt, mutta mahdollisuus pidetään auki. Kehittäjä hyväksyi säännöt 31.12.2026. Tausta ja tilanne ovat [arkkitehtuurimuistiossa](docs/33-arkkitehtuuri.md).

1. **Muokkaus ei tiedä ikkunasta.** Tee toiminnosta funktio, joka saa kohteen ja valinnan ja palauttaa tai toteuttaa muutoksen. Näppäin, valikko ja Ctrl+K kutsuvat samaa funktiota. Älä jäljittele näppäinpainallusta uudessa komennossa.
2. **Yksi muutos on yksi kumousaskel** riippumatta siitä, mistä se käynnistettiin. Tämä ei edellytä näkymien yhteistä kumoushistoriaa.
3. **Raidoilla, kuvioilla ja osilla on pysyvät tunnisteet.** Älä tallenna uusia viittauksia pelkkinä järjestysnumeroina sen jälkeen, kun tunnisteet on toteutettu.
4. **Komennolla on pysyvä nimi**, esimerkiksi `kuvio.transponoi`, erillään näkyvästä tekstistä ja pikanäppäimestä.

Noudata sääntöjä uudessa koodissa. Siirrä vanha koodi, kun muokkaat sitä muutenkin. Älä tee siirtoa erillisenä isona remonttina ilman kehittäjän lupaa.
