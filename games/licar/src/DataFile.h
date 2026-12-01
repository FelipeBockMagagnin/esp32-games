// The game's data file (its replays and the maps beaten), which it appends to and reads back from
// the start, kept in RAM and trimmed to what NVS stores
#ifndef DATA_FILE_H
#define DATA_FILE_H

#include <stddef.h>
#include <string.h>

class DataFile
{
public:
    // Every game shares the 20 KB NVS partition. The RAM copy has room for one more replay
    // (at most about 1.3 KB) past what is kept.
    static const size_t KEEP = 2048;
    static const size_t ROOM = KEEP + 2048;

    void load(const char *bytes, size_t len)
    {
        size_ = len <= KEEP ? len : 0;
        memcpy(data_, bytes, size_);
        read_ = 0;
    }

    const char *bytes() const { return data_; }
    size_t size() const { return size_; }

    // 0 at the end, and the next read starts over
    char next()
    {
        if (read_ >= size_)
        {
            read_ = 0;
            return 0;
        }
        return data_[read_++];
    }

    // Also rewinds, as the game expects. True when an entry was finished and the file trimmed,
    // which is when it should be saved: the game writes an entry in pieces and ends it with a
    // newline.
    bool append(const char *str)
    {
        read_ = 0;
        if (str == nullptr || *str == 0)
        {
            return false;
        }
        size_t len = strlen(str);
        size_t room = ROOM - size_;
        memcpy(data_ + size_, str, len < room ? len : room);
        size_ += len < room ? len : room;
        if (str[len - 1] != '\n')
        {
            return false;
        }
        compact();
        return true;
    }

    // Keeps the newest replay of each map and every beaten map, then drops the oldest replays
    // until the file fits in KEEP. Entries start with '#': R for a replay, B for a beaten map.
    void compact()
    {
        static const int MAX_ENTRIES = 64;
        size_t starts[MAX_ENTRIES];
        size_t lens[MAX_ENTRIES];
        bool keep[MAX_ENTRIES];
        int count = 0;
        for (size_t i = 0; i < size_ && count < MAX_ENTRIES; i++)
        {
            if (data_[i] != '#')
            {
                continue;
            }
            size_t end = i + 1;
            while (end < size_ && data_[end] != '#')
            {
                end++;
            }
            starts[count] = i + 1;
            lens[count] = end - i - 1;
            keep[count] = lens[count] > 1 && (data_[i + 1] == 'R' || data_[i + 1] == 'B');
            count++;
            i = end - 1;
        }

        size_t total = 0;
        for (int a = 0; a < count; a++)
        {
            const char *entry = data_ + starts[a];
            size_t key = this->key(entry, lens[a]);
            for (int b = a + 1; keep[a] && b < count; b++)
            {
                const char *later = data_ + starts[b];
                if (keep[b] && key == this->key(later, lens[b]) && memcmp(entry, later, key) == 0)
                {
                    keep[a] = false;
                }
            }
            if (keep[a])
            {
                total += lens[a] + 1;
            }
        }
        for (int a = 0; a < count && total > KEEP; a++)
        {
            if (keep[a] && data_[starts[a]] == 'R')
            {
                keep[a] = false;
                total -= lens[a] + 1;
            }
        }

        // Kept entries only ever move towards the start
        size_t len = 0;
        for (int a = 0; a < count; a++)
        {
            if (keep[a] && len + lens[a] + 1 <= KEEP)
            {
                data_[len++] = '#';
                memmove(data_ + len, data_ + starts[a], lens[a]);
                len += lens[a];
            }
        }
        size_ = len;
        read_ = 0;
    }

private:
    // What two entries share when the later one replaces the earlier: a replay's map, which is
    // its name up to the time the game wrote after the last space, or a whole beaten-map entry
    static size_t key(const char *entry, size_t len)
    {
        if (entry[0] != 'R')
        {
            return len;
        }
        size_t end = 0;
        while (end < len && entry[end] != ';')
        {
            end++;
        }
        while (end > 1 && entry[end - 1] != ' ')
        {
            end--;
        }
        return end;
    }

    char data_[ROOM];
    size_t size_ = 0;
    size_t read_ = 0;
};

#endif // DATA_FILE_H
