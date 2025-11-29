#include <vector>
#include <list>
#include <set>
#include <string>
#include <iostream>
#include <iomanip>
#include "imdb.h"
#include "path.h"
#include <queue>
#include <unordered_set>
#include <map>
using namespace std;

//task specified constant used in dfs
const int MAX_PATH_LENGTH = 5;

/**
 * Using the specified prompt, requests that the user supply
 * the name of an actor or actress.  The code returns
 * once the user has supplied a name for which some record within
 * the referenced imdb existsif (or if the user just hits return,
 * which is a signal that the empty string should just be returned.)
 *
 * @param prompt the text that should be used for the meaningful
 *               part of the user prompt.
 * @param db a reference to the imdb which can be used to confirm
 *           that a user's response is a legitimate one.
 * @return the name of the user-supplied actor or actress, or the
 *         empty string.
 */

static string promptForActor(const string& prompt, const imdb& db)
{
  string response;
  while (true) {
    cout << prompt << " [or <enter> to quit]: ";
    getline(cin, response);
    if (response == "") return "";
    vector<film> credits;
    if (db.getCredits(response, credits)) return response;
    cout << "We couldn't find \"" << response << "\" in the movie database. "
	 << "Please try again." << endl;
  }
}

/**
 * Implements Breadth-First Search (BFS) to find the shortest path between 
 * the source and target actors.
 * 
 * @param source is actor we are starting search from
 * 
 * @param target is actor we are willing to reach
 * 
 * @param db is imdb object, where all the data is stored
 * 
 * @param cachedActors cached films for actors
 * 
 * @param cachedMovies cached actors for films
 * 
 * I preferred to use queue and two visited sets
 */

void generateShortestPath(const string& source, const string& target, const imdb& db,
                          map<string, vector<film>>& cachedActors, 
                          map<film, vector<string>>& cachedMovies) {
  queue<path> allPaths;
  set<string> visitedPlayers;
  set<film> visitedFilms;

  path starting(source);
  visitedPlayers.insert(source);
  allPaths.push(starting);

  while (!allPaths.empty() && allPaths.front().getLength() <= MAX_PATH_LENGTH) {
    path currPath = allPaths.front(); allPaths.pop();

    string lastActor = currPath.getLastPlayer();

    // get movies for lastActor (use cached pointer to avoid copies)
    const vector<film>* moviesPtr = nullptr;
    auto itActor = cachedActors.find(lastActor);
    vector<film> tmpMovies;
    if (itActor != cachedActors.end()) {
      moviesPtr = &itActor->second;
    } else {
      if (db.getCredits(lastActor, tmpMovies)) {
        // insert into cache and get pointer to stored vector, move makes sure it does not get copied
        auto res = cachedActors.emplace(lastActor, move(tmpMovies));
        moviesPtr = &res.first->second;
      } else {
        // actor not found so we skip expansion
        continue;
      }
    }

    // iterate movies, we still use & to avoid copying but also use const so it does not change
    for (const film& movie : *moviesPtr) {
      if (visitedFilms.count(movie)) continue;

      visitedFilms.insert(movie);
      // we use pointer here as well to avoid unnecessary copies
      const vector<string>* castPtr = nullptr;
      auto itFilm = cachedMovies.find(movie);
      vector<string> tmpCast;
      if (itFilm != cachedMovies.end()) {
        castPtr = &itFilm->second;
      } else {
        if (db.getCast(movie, tmpCast)) {
          auto res = cachedMovies.emplace(movie, move(tmpCast));
          castPtr = &res.first->second;
        } else {
          // movie not found so we skip
          continue;
        }
      }

      // iterate over cast with& again
      for (const string& actor : *castPtr) {
        if (visitedPlayers.count(actor)) continue;

        visitedPlayers.insert(actor);
        path clonedPath = currPath;
        clonedPath.addConnection(movie, actor);

        if (actor == target) {
          cout << clonedPath << endl;
          return;
        }
        allPaths.push(move(clonedPath)); // we avoid copying here again :)
      }
    }
  }

  cout << endl << "No path between those two people could be found." << endl << endl;
}


/**
 * Serves as the main entry point for the six-degrees executable.
 * There are no parameters to speak of.
 *
 * @param argc the number of tokens passed to the command line to
 *             invoke this executable.  It's completely ignored
 *             here, because we don't expect any arguments.
 * @param argv the C strings making up the full command line.
 *             We expect argv[0] to be logically equivalent to
 *             "six-degrees" (or whatever absolute path was used to
 *             invoke the program), but otherwise these are ignored
 *             as well.
 * @return 0 if the program ends normally, and undefined otherwise.
 */

int main(int argc, const char *argv[])
{
  imdb db(determinePathToData(argv[1])); // inlined in imdb-utils.h
  if (!db.good()) {
    cout << "Failed to properly initialize the imdb database." << endl;
    cout << "Please check to make sure the source files exist and that you have permission to read them." << endl;
    return 1;
  }

  // cache the results of imdb method calls
  map<string, vector<film>> cachedActors;
  map<film, vector<string>> cachedMovies;

  while (true) {
    string source = promptForActor("Actor or actress", db);
    if (source == "") break;
    string target = promptForActor("Another actor or actress", db);
    if (target == "") break;
    if (source == target) {
      cout << "Good one.  This is only interesting if you specify two different people." << endl;
    } else {
      generateShortestPath(source, target, db, cachedActors, cachedMovies);
    }
  }
  
  cout << "Thanks for playing!" << endl;
  return 0;
}
