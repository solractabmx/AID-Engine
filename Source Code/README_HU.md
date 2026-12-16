# AID Engine – Source Code

A motor egyetlen hiteles, szerkeszthető C++ forrása az `../SDK/AIDEngine/` könyvtár.

- Nyilvános C++ API: `../SDK/AIDEngine/include/`
- Motor implementáció: `../SDK/AIDEngine/src/`
- SDK build-konfiguráció: `../SDK/AIDEngine/CMakeLists.txt`

Ez a `Source Code` könyvtár szándékosan nem tartalmaz második forráskód-másolatot.
A különálló forráscsomag az SDK könyvtárból állítható elő.

Az Android alkalmazásspecifikus JNI és Bunker Assault adapter kódja:
`../app/src/main/cpp/gameplay_adapter/`

Az alkalmazás natív buildje a központi SDK-t közvetlenül a
`../SDK/AIDEngine/` útvonalról használja.
