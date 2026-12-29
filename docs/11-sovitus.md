# Loimi 0.2.0 · Sovitus

Yksi **osa** on yksi paikka kappaleen soittojärjestyksessä. Se valitsee jokaiselle neljälle raidalle oman **kuvion**. Raitojen numerointi on itsenäinen. Rumpujen kuvio 01 ja basson kuvio 01 sisältävät eri nuotit.

## Kokeile ensin kahta erilaista rumpuosuutta

1. Tee osaan 01 pitkä sointu ja toiselle raidalle lyhyt rumpukuvio. Avaa rumpuraidan **Koko osa** ja valitse 16 riviä. Osa voi olla esimerkiksi 64 riviä pitkä.
2. Paina **Ctrl+D** tai **Toista**. Nyt osat 01 ja 02 käyttävät samoja kuvioita. Kuvion perässä oleva ×2 kertoo, että muutos kuuluu molemmissa osissa.
3. Valitse osan 02 rumpuraita ja paina **Ctrl+Shift+D**. Tämä tekee vain rummuista itsenäisen kopion. Muuta iskuja. Sointuraita pysyy linkitettynä.
4. **F5** soittaa molemmat osat alusta. **F6** kierrättää yhtä osaa. **Alt+vasen/oikea** vaihtaa valitun raidan kuviota heti myös kierron aikana. Muutos jää sovitukseen. **Ctrl+Z** kumoaa sen.
5. Tallenna uudella nimellä. Avaa uudestaan ja kokeile **Vie WAV**. Vienti kattaa kaikki osat vasemmalta oikealle ja lisää loppuun kaksi sekuntia jälkisointia.

## Komennot

| Näppäin | Toiminta |
| --- | --- |
| Ctrl+Insert | Lisää tyhjä osa nykyisen jälkeen |
| Ctrl+D | Lisää linkitetty toisto nykyisen jälkeen |
| Ctrl+Delete | Poista nykyinen osa. Kuviot jäävät talteen. |
| Ctrl+Page Up / Down | Valitse edellinen tai seuraava osa |
| Ctrl+Shift+Page Up / Down | Siirrä valittua osaa soittojärjestyksessä |
| Alt+N | Valitse raidalle uusi tyhjä kuvio |
| Ctrl+Shift+D | Irrota valitun raidan kuvio omaksi kopioksi |
| Alt+vasen / oikea | Vaihda raidalla edelliseen tai seuraavaan kuvioon |
| F5 / F6 / Ctrl+F6 | Kappale alusta / valittu osa kiertoon / kierto kursorista |
| F7 / Ctrl+F7 | Soita merkistä tai kursorista kappaleen loppuun / merkitse rivi |
| F8 | Pysäytä |

Kuvio-painike avaa raidan omat kuviot. Kierto-painike valitsee kuvion pituuden. Koko osa seuraa osan rivimäärää. Lyhyen kuvion himmennetyt toistot viittaavat alkupään riveihin. Niihin kirjoittaminen muuttaa samaa lähderiviä. Osan loppuun osuva vajaa kierros katkeaa osan rajalla. Kierto alkaa alusta seuraavassa osassa, myös linkitetyllä raidalla. Pitkän äänen jatkumista osarajan yli ei vielä tueta.

Jos haluat kuunnella kuviovaihtoja yhden pitkän soinnun päällä, käytä F6:ta ja vaihda vain rumpuraidan kuviota saman osan sisällä. Kuviovaihtoa ei vielä ajasteta seuraavaan tahtiin. Tempon tai kappaleen kokonaispituuden muuttaminen pysäyttää toiston. Tempo on yhteinen. Rajat ovat 64 osaa, 64 kuviota raitaa kohti ja 128 riviä osaa kohti.

## Tallennus ja vanhat tiedostot

Loimi avaa 0.1.0-projektin yhtenä osana. 0.2.0 tallentaa uuden L2-muodon myös yhden osan projekteille. Vanha versio ei avaa uutta muotoa. Säilytä alkuperäinen käyttämällä Ctrl+Shift+S. Katso [perusnäppäimet](09-tracker.md).
