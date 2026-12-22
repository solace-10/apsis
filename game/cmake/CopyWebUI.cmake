# Replaces DESTINATION with the webapp's static build in SOURCE, if there is one. Run as a script
# (cmake -P) after every native build; see game/CMakeLists.txt.
if(NOT EXISTS "${SOURCE}/index.html")
    message(WARNING "No web UI build in ${SOURCE}: run `npm run build` in webapp/ for the native UI.")
    return()
endif()
# Replaced rather than updated, as the build's file names are content hashes that change every time.
file(REMOVE_RECURSE "${DESTINATION}")
file(COPY "${SOURCE}/" DESTINATION "${DESTINATION}")
