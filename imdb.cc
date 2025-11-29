using namespace std;
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include "imdb.h"
#include <string.h> // for strcmp

const char* const imdb::kActorFileName = "actordata";
const char* const imdb::kMovieFileName = "moviedata";
const int STARTING_YEAR = 1900;

/**
 * Struct actorKey
 * ------------------
 * Used in getCredits Method
 * This is struct that stores name of actor or actress,
 * and also start of actorFile, so when it searches in int array
 * it can easily move to actor/actress info and check
 * whether it's correct.
 *
 * @param name the name of the actor or actresses.
 * @param fileOfActor start of an actorFile
 *
 * I made fileOfActor const, because I could not write actorFile
 * in it otherwise, since in imdb.h we have actorFile as const.
 *
 * Same reason why name is const. But I used char* and not string,
 * because then I use strcmp, which is actually for C strings.
 */

struct actorKey {
    const char* name;
    const void* fileOfActor;
};

/**
 * Function: compareActors
 * ------------------
 * Used in getCredits Method
 * This is a function which is passed to bsearch in order
 * to compare with our key and determine if the chosen one is
 * correct.
 *
 * @param actor it's void*, but there is actorKey struct info written there
 * @param offset it's void*, but offset is written there (int value in that array)
 */

int compareActors(const void* actor, const void* offset) {
    actorKey actName = *(actorKey*)actor;
    int off = *(int*)offset;

    char* correspondingAct = (char*)((char*)actName.fileOfActor + off);
    return strcmp(actName.name, correspondingAct);
}

/**
 * Struct movieKey
 * ------------------
 * Used in getCast Method
 * This is struct that stores film
 * and also start of movieFile, so when it searches in int array
 * it can easily move to film info and check
 * whether it's correct.
 *
 * @param movie struct that was defined in imdb-utils.h
 * @param fileOfMovies start of a movieFile
 */

struct movieKey {
    film movie;
    const void* fileOfMovies;
};

/**
 * Function: compareMovies
 * ------------------
 * Used in getCast Method
 * This is a function which is passed to bsearch in order
 * to compare with our key and determine if the chosen one is
 * correct.
 *
 * @param movie it's void*, but there is movieKey struct info written there
 * @param offset it's void*, but offset is written there (int value in that array)
 */

int compareMovies(const void* movie, const void* offset) {
    movieKey key = *(movieKey*)movie;
    film currMovie = key.movie;
    int off = *(int*)offset;

    void* movieInfo = (char*)key.fileOfMovies + off;
    string otherMovieName = (char*)movieInfo;

    unsigned char deltaYear = *(unsigned char*)((char*)movieInfo + otherMovieName.size() + 1);

    int movieYear = STARTING_YEAR + (int)deltaYear;
    film otherFilm;
    otherFilm.title = otherMovieName;
    otherFilm.year = movieYear;

    if (currMovie == otherFilm) {
        return 0;
    }
    else if (currMovie < otherFilm) {
        return -1;
    }
    return 1;
}

imdb::imdb(const string& directory) {
    const string actorFileName = directory + "/" + kActorFileName;
    const string movieFileName = directory + "/" + kMovieFileName;

    actorFile = acquireFileMap(actorFileName, actorInfo);
    movieFile = acquireFileMap(movieFileName, movieInfo);
}

bool imdb::good() const {
    return !( (actorInfo.fd == -1) || (movieInfo.fd == -1) );
}

/**
 * imdb private class function: getThatFilm
 * ------------------
 * This is a function which searches with proper offset in movieFile
 * bit array and collects films that were standing at those offsets.
 *
 * @param offset it's int, that has offset in movieFile array
 * @param films vector where actual films are stored
 */

void imdb::getThatFilm(const int& offset, vector<film>& films) const {
    void* movieInfo = (char*)movieFile + offset;
    string movieName = (char*)movieInfo;
    
    // year is one byte after title
    unsigned char deltaYear = *(unsigned char*)((char*)movieInfo + movieName.size() + 1);

    int movieYear = STARTING_YEAR + (int)deltaYear;
    film currentFilm;
    currentFilm.title = movieName;
    currentFilm.year = movieYear;

    films.push_back(currentFilm);
}

/**
 * imdb public method getCredits
 * ------------------
 * What this function does is written in imdb.h
 *
 * I just created actorKey struct, which contains name of player
 * and also actorFile, so we have access to actual strings with
 * corresponding offsets. Then just find that string, read
 * ints that get us to films in movieFile and store in films vector
 */

bool imdb::getCredits(const string& player, vector<film>& films) const {
    if (!good() || actorFile == NULL || movieFile == NULL) return false; // make sure everything is set up

    int numOfActors = *(int*)actorFile;
    int* intArray = (int*)((char*)actorFile + sizeof(int));

    actorKey key;
    key.name = player.c_str(); // transforms it to const char*
    key.fileOfActor = actorFile;

    int* res = (int*)bsearch(&key, intArray, numOfActors, sizeof(int), compareActors);
    if (res == NULL) {
        return false;
    }

    void* actorInfo = (char*)actorFile + *res;
    int offset = 0;
    offset += player.size() + 1; // add name part with \0
    offset += player.size() % 2 == 0; // adds one \0 if without ending \0 its size is even

    short numOfMovies = *(short*)((char*)actorInfo + offset);
    offset += sizeof(short);

    offset += (offset % 4 == 0) ? 0 : 2; // adds two /0 if not multiple of 4

    for (int i = 0; i < numOfMovies; i++) {
        int filmOffset = *(int*)((char*)actorInfo + offset + sizeof(int) * i);
        getThatFilm(filmOffset, films);
    }

    return true;
}

/**
 * imdb private class function: getThatActor
 * ------------------
 * This is a function which searches with proper offset in actorFile
 * bit array and collects actors that were standing at those offsets.
 *
 * @param offset it's int, that has offset in actorFile array
 * @param players vector where actual actors strings are stored
 */

void imdb::getThatActor(const int& offset, vector<string>& players) const {
    void* actorInfo = (char*)actorFile + offset;
    string movieName = (char*)actorInfo;
    players.push_back(movieName);
}

/**
 * imdb public method getCast
 * ------------------
 * What this function does is written in imdb.h
 *
 * I just created movieKey struct, which contains film
 * and also movieFile, so we have access to actual films with
 * corresponding offsets. Then just find that film, read
 * ints that get us to actors in actorFile and store in players vector
 */

bool imdb::getCast(const film& movie, vector<string>& players) const {
    if (!good() || actorFile == NULL || movieFile == NULL) return false; // make sure everything is set up

    int numOfMovies = *(int*)movieFile;
    int* intArray = (int*)((char*)movieFile + sizeof(int));

    movieKey key;
    key.movie = movie;
    key.fileOfMovies = movieFile;

    int* res = (int*)bsearch(&key, intArray, numOfMovies, sizeof(int), compareMovies);
    if (res == NULL) {
        return false;
    }

    void* movieInfo = (char*)movieFile + *res;
    int offset = 0;
    offset += movie.title.size() + 1 + 1; // add name part with \0 and add one byte for year
    offset += offset % 2 != 0; // adds one \0 if current offset is odd

    short numOfActors = *(short*)((char*)movieInfo + offset);
    offset += sizeof(short);

    offset += (offset % 4 == 0) ? 0 : 2; // adds two /0 if not multiple of 4

    for (int i = 0; i < numOfActors; i++) {
        int actorOffset = *(int*)((char*)movieInfo + offset + sizeof(int) * i);
        getThatActor(actorOffset, players);
    }

    return true;
}

imdb::~imdb() {
    releaseFileMap(actorInfo);
    releaseFileMap(movieInfo);
}

// ignore everything below... it's all UNIXy stuff in place to make a file look like
// an array of bytes in RAM.. 
const void *imdb::acquireFileMap(const string& fileName, struct fileInfo& info)
{
  struct stat stats;
  stat(fileName.c_str(), &stats);
  info.fileSize = stats.st_size;
  info.fd = open(fileName.c_str(), O_RDONLY);
  return info.fileMap = mmap(0, info.fileSize, PROT_READ, MAP_SHARED, info.fd, 0);
}

void imdb::releaseFileMap(struct fileInfo& info)
{
  if (info.fileMap != NULL) munmap((char *) info.fileMap, info.fileSize);
  if (info.fd != -1) close(info.fd);
}