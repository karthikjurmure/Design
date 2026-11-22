
#include <bits/stdc++.h>
using namespace std;

// ==========================================
// 1. SONG CLASS
// ==========================================

class Song {
private:
    int songId;
    string title;
    string artist;
    string album;
    int duration;

public:
    Song(int id, string t, string a, string al, int d) {
        songId = id;
        title = t;
        artist = a;
        album = al;
        duration = d;
    }

    int getId() const {
        return songId;
    }

    string getTitle() const {
        return title;
    }

    string getArtist() const {
        return artist;
    }

    void display() const {
        cout << songId << " | " << title
             << " | " << artist
             << " | " << album
             << " | " << duration << " sec\n";
    }
};


// ==========================================
// 2. MUSIC LIBRARY CLASS
// ==========================================

class MusicLibrary {
private:
    vector<Song> songs;

public:
    void addSong(const Song& song) {

        for (const Song& s : songs) {
            if (s.getId() == song.getId()) {
                cout << "Song already exists!\n";
                return;
            }
        }

        songs.push_back(song);
        cout << "Song added to library.\n";
    }

    void removeSong(int songId) {

        for (auto it = songs.begin(); it != songs.end(); it++) {

            if (it->getId() == songId) {
                songs.erase(it);
                cout << "Song removed.\n";
                return;
            }
        }

        cout << "Song not found.\n";
    }

    Song* getSong(int songId) {

        for (Song& song : songs) {
            if (song.getId() == songId) {
                return &song;
            }
        }

        return nullptr;
    }

    vector<int> getAllSongIds() const {

        vector<int> ids;

        for (const Song& song : songs) {
            ids.push_back(song.getId());
        }

        return ids;
    }

    void searchSong(string keyword) {

        bool found = false;

        for (const Song& song : songs) {

            if (song.getTitle().find(keyword) != string::npos ||
                song.getArtist().find(keyword) != string::npos) {

                song.display();
                found = true;
            }
        }

        if (!found) {
            cout << "No matching songs found.\n";
        }
    }

    void displaySongs() const {

        cout << "\n--- MUSIC LIBRARY ---\n";

        for (const Song& song : songs) {
            song.display();
        }
    }
};


// ==========================================
// 3. PLAYLIST CLASS
// ==========================================

class Playlist {
private:
    int playlistId;
    string name;

    // Store song IDs instead of copying Song objects.
    vector<int> songIds;

public:
    Playlist(int id, string n) {
        playlistId = id;
        name = n;
    }

    int getId() const {
        return playlistId;
    }

    string getName() const {
        return name;
    }

    void addSong(int songId) {

        if (find(songIds.begin(), songIds.end(), songId)
            != songIds.end()) {

            cout << "Song already exists in playlist.\n";
            return;
        }

        songIds.push_back(songId);
        cout << "Song added to playlist.\n";
    }

    void removeSong(int songId) {

        auto it = find(songIds.begin(), songIds.end(), songId);

        if (it == songIds.end()) {
            cout << "Song not found in playlist.\n";
            return;
        }

        songIds.erase(it);
        cout << "Song removed from playlist.\n";
    }

    vector<int> getSongIds() const {
        return songIds;
    }

    void display(const MusicLibrary& library) const {

        cout << "\nPlaylist: " << name << "\n";

        for (int id : songIds) {

            // Display through the library in the main
            // implementation using a non-const lookup.
            cout << "Song ID: " << id << "\n";
        }
    }
};


// ==========================================
// 4. PLAYBACK STATE
// ==========================================

enum class PlaybackState {
    STOPPED,
    PLAYING,
    PAUSED
};


// ==========================================
// 5. STRATEGY PATTERN INTERFACE
// ==========================================

class PlaybackStrategy {
public:

    virtual void configure(int size, int currentIndex) = 0;

    virtual int getNextIndex(int currentIndex) = 0;

    virtual int getPreviousIndex(int currentIndex) = 0;

    virtual ~PlaybackStrategy() {}
};


// ==========================================
// 6. SEQUENTIAL STRATEGY
// ==========================================

class SequentialStrategy : public PlaybackStrategy {
public:

    void configure(int size, int currentIndex) override {
        // No additional initialization required.
    }

    int getNextIndex(int currentIndex) override {
        return currentIndex + 1;
    }

    int getPreviousIndex(int currentIndex) override {
        return currentIndex - 1;
    }
};


// ==========================================
// 7. SHUFFLE STRATEGY
// ==========================================

class ShuffleStrategy : public PlaybackStrategy {
private:
    vector<int> shuffledIndices;
    int currentPosition;

public:

    ShuffleStrategy() {
        currentPosition = 0;
    }

    void configure(int size, int currentIndex) override {

        shuffledIndices.clear();

        // Exclude the currently playing song.
        for (int i = 0; i < size; i++) {

            if (i != currentIndex) {
                shuffledIndices.push_back(i);
            }
        }

        // Randomize remaining song indices.
        random_device rd;
        mt19937 gen(rd());

        shuffle(shuffledIndices.begin(),
                shuffledIndices.end(), gen);

        // Keep current song at the beginning
        // of the new playback sequence.
        shuffledIndices.insert(
            shuffledIndices.begin(), currentIndex
        );

        currentPosition = 0;
    }

    int getNextIndex(int currentIndex) override {

        if (currentPosition + 1 >= (int)shuffledIndices.size()) {
            return -1;
        }

        currentPosition++;

        return shuffledIndices[currentPosition];
    }

    int getPreviousIndex(int currentIndex) override {

        if (currentPosition == 0) {
            return -1;
        }

        currentPosition--;

        return shuffledIndices[currentPosition];
    }
};


// ==========================================
// 8. MUSIC PLAYER CLASS
// ==========================================

class MusicPlayer {
private:

    MusicLibrary& library;

    vector<int> currentSongs;

    int currentIndex;

    PlaybackState state;

    SequentialStrategy sequentialStrategy;
    ShuffleStrategy shuffleStrategy;

    PlaybackStrategy* strategy;

public:

    MusicPlayer(MusicLibrary& lib)
        : library(lib) {

        currentIndex = -1;

        state = PlaybackState::STOPPED;

        strategy = &sequentialStrategy;
    }

    // Play entire music library.
    void playLibrary() {

        currentSongs = library.getAllSongIds();

        if (currentSongs.empty()) {
            cout << "Library is empty.\n";
            return;
        }

        currentIndex = 0;

        strategy->configure(
            currentSongs.size(), currentIndex
        );

        playCurrentSong();
    }

    // Play a selected playlist.
    void playPlaylist(const Playlist& playlist) {

        currentSongs = playlist.getSongIds();

        if (currentSongs.empty()) {
            cout << "Playlist is empty.\n";
            return;
        }

        // Remove IDs that no longer exist in library.
        currentSongs.erase(
            remove_if(
                currentSongs.begin(),
                currentSongs.end(),
                [&](int id) {
                    return library.getSong(id) == nullptr;
                }
            ),
            currentSongs.end()
        );

        if (currentSongs.empty()) {
            cout << "No valid songs in playlist.\n";
            return;
        }

        currentIndex = 0;

        strategy->configure(
            currentSongs.size(), currentIndex
        );

        playCurrentSong();
    }

    // Play current song.
    void playCurrentSong() {

        if (currentIndex < 0 ||
            currentIndex >= (int)currentSongs.size()) {
            return;
        }

        int songId = currentSongs[currentIndex];

        Song* song = library.getSong(songId);

        if (song == nullptr) {
            cout << "Song no longer exists.\n";
            state = PlaybackState::STOPPED;
            return;
        }

        state = PlaybackState::PLAYING;

        cout << "\nNow Playing: ";
        song->display();
    }

    void pause() {

        if (state != PlaybackState::PLAYING) {
            cout << "No song is currently playing.\n";
            return;
        }

        state = PlaybackState::PAUSED;

        cout << "Music paused.\n";
    }

    void resume() {

        if (state != PlaybackState::PAUSED) {
            cout << "Player is not paused.\n";
            return;
        }

        state = PlaybackState::PLAYING;

        cout << "Music resumed.\n";

        playCurrentSong();
    }

    void stop() {

        state = PlaybackState::STOPPED;

        cout << "Music stopped.\n";
    }

    void next() {

        if (state == PlaybackState::STOPPED ||
            currentIndex == -1) {

            cout << "Start playback first.\n";
            return;
        }

        int nextIndex =
            strategy->getNextIndex(currentIndex);

        if (nextIndex == -1 ||
            nextIndex >= (int)currentSongs.size()) {

            cout << "End of playlist.\n";
            state = PlaybackState::STOPPED;
            return;
        }

        currentIndex = nextIndex;

        playCurrentSong();
    }

    void previous() {

        if (state == PlaybackState::STOPPED ||
            currentIndex == -1) {

            cout << "Start playback first.\n";
            return;
        }

        int previousIndex =
            strategy->getPreviousIndex(currentIndex);

        if (previousIndex < 0) {

            cout << "Already at first song.\n";
            return;
        }

        currentIndex = previousIndex;

        playCurrentSong();
    }

    // Change playback strategy at runtime.
    void setShuffle(bool enabled) {

        if (enabled) {

            strategy = &shuffleStrategy;

        } else {

            strategy = &sequentialStrategy;
        }

        // Preserve currently playing song.
        if (currentIndex != -1) {

            strategy->configure(
                currentSongs.size(), currentIndex
            );
        }

        cout << (enabled
                 ? "Shuffle enabled.\n"
                 : "Shuffle disabled.\n");
    }

    PlaybackState getState() const {
        return state;
    }
};


// ==========================================
// 9. USER CLASS
// ==========================================

class User {
private:

    int userId;
    string name;

    // Reference to shared music library.
    MusicLibrary& library;

    vector<Playlist> playlists;

    MusicPlayer player;

public:

    User(int id, string n, MusicLibrary& lib)
        : userId(id),
          name(n),
          library(lib),
          player(lib) {}

    MusicPlayer& getPlayer() {
        return player;
    }

    void browseLibrary() {
        library.displaySongs();
    }

    void searchSongs(string keyword) {
        library.searchSong(keyword);
    }

    void createPlaylist(int id, string name) {

        playlists.emplace_back(id, name);

        cout << "Playlist created: " << name << "\n";
    }

    void addSongToPlaylist(int playlistId, int songId) {

        // Validate song exists in shared library.
        if (library.getSong(songId) == nullptr) {
            cout << "Song does not exist in library.\n";
            return;
        }

        for (Playlist& playlist : playlists) {

            if (playlist.getId() == playlistId) {

                playlist.addSong(songId);
                return;
            }
        }

        cout << "Playlist not found.\n";
    }

    Playlist* getPlaylist(int playlistId) {

        for (Playlist& playlist : playlists) {

            if (playlist.getId() == playlistId) {
                return &playlist;
            }
        }

        return nullptr;
    }

    void displayPlaylists() {

        cout << "\n--- " << name << "'s PLAYLISTS ---\n";

        for (const Playlist& playlist : playlists) {
            cout << playlist.getId()
                 << " | " << playlist.getName() << "\n";
        }
    }
};


// ==========================================
// 10. MAIN FUNCTION - DEMO
// ==========================================

int main() {

    // Shared music library.
    MusicLibrary library;

    library.addSong(
        Song(1, "Perfect", "Ed Sheeran", "Divide", 263)
    );

    library.addSong(
        Song(2, "Blinding Lights", "The Weeknd", "After Hours", 200)
    );

    library.addSong(
        Song(3, "Shape of You", "Ed Sheeran", "Divide", 234)
    );

    library.addSong(
        Song(4, "Believer", "Imagine Dragons", "Evolve", 204)
    );

    library.addSong(
        Song(5, "Stay", "Justin Bieber", "Justice", 141)
    );


    // Multiple users access the same library.
    User user1(101, "Karthik", library);

    User user2(102, "Rahul", library);


    // User 1 creates playlist.
    user1.createPlaylist(1, "My Favorites");

    user1.addSongToPlaylist(1, 1);
    user1.addSongToPlaylist(1, 3);
    user1.addSongToPlaylist(1, 4);


    // User 2 creates independent playlist.
    user2.createPlaylist(2, "My Playlist");

    user2.addSongToPlaylist(2, 2);
    user2.addSongToPlaylist(2, 5);


    // Browse shared music library.
    user1.browseLibrary();


    // Play user's playlist.
    Playlist* playlist = user1.getPlaylist(1);

    if (playlist != nullptr) {

        MusicPlayer& player = user1.getPlayer();

        player.playPlaylist(*playlist);

        player.next();

        player.pause();

        player.resume();

        // Enable shuffle at runtime.
        player.setShuffle(true);

        player.next();

        player.previous();

        // Disable shuffle.
        player.setShuffle(false);

        player.next();

        player.stop();
    }

    return 0;
}
