#include "component/botlib/pregame.hpp"
#include "component/botlib/botcontrol.hpp"
#include "component/botlib/jb.hpp"

#include "component/botlib/console.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace jb::bots
{
    static const char* const bakedNames[] = { "Dismay", "xKaimma", "GRIIM tB", "IReapZz", "xKazus", "xLXS", 
        "Seuz", "Crossy", "VanillaPWNZ", "elliot", "lukk", "wifibeachh", "lnphect",
        "HARRY", "EX1TE", "CHANFLEZOR", "Michael Oliver" , "TWINZ" , "Xevs" , "Toru", "rwhxo", "momo5502",
        "COKA", "Jebus", "xoxor4d", "ZeRoY", "yolarrydabomb", "Santahunter", "7avern", "Renzy" , "lil suislide", "digga d", "Escapee", "Razzaffa", "Sass", };
    static constexpr int bakedNameCount = sizeof(bakedNames) / sizeof(bakedNames[0]);

    static constexpr const char* nameFile = "botnames.txt";
    static constexpr int fileNameMax = 256;
    static constexpr int nameMaxLength = 32;

    static char fileNames[fileNameMax][nameMaxLength];
    static const char* namePool[fileNameMax + bakedNameCount];
    static int preferredCount = 0;
    static int poolCount = 0;

    static bool IsPooled(const char* name)
    {
        for (int i = 0; i < poolCount; ++i)
        {
            if (_stricmp(namePool[i], name) == 0)
            {
                return true;
            }
        }
        return false;
    }

    static void CleanName(const char* line, char* out)
    {
        int length = 0;
        for (const char* at = line; *at && length < nameMaxLength - 1; ++at)
        {
            char c = *at;
            if (c == '\t')
            {
                c = ' ';
            }
            if (static_cast<unsigned char>(c) < 0x20 || c == '\\' || c == '"' || (c == ' ' && length == 0))
            {
                continue;
            }
            out[length++] = c;
        }
        while (length > 0 && out[length - 1] == ' ')
        {
            --length;
        }
        out[length] = 0;
    }

    static int ReadNameFile(const char* path)
    {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "r") != 0 || !file)
        {
            return -1;
        }

        int count = 0;
        bool isFirstLine = true;
        char line[512];
        while (count < fileNameMax && std::fgets(line, sizeof(line), file))
        {
            const char* start = line;
            if (isFirstLine && std::strncmp(start, "\xEF\xBB\xBF", 3) == 0)
            {
                start += 3;
            }
            isFirstLine = false;

            char name[nameMaxLength] = {};
            CleanName(start, name);
            if (!name[0] || IsPooled(name))
            {
                continue;
            }
            strcpy_s(fileNames[count], name);
            namePool[poolCount++] = fileNames[count];
            ++count;
        }
        std::fclose(file);
        return count;
    }

    static void WriteNameFile(const char* path)
    {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "w") != 0 || !file)
        {
            ::console::Print("bots: could not write %s\n", path);
            return;
        }
        for (const char* name : bakedNames)
        {
            std::fprintf(file, "%s\n", name);
        }
        std::fclose(file);
        ::console::Print("bots: wrote %d names to %s\n", bakedNameCount, path);
    }

    static void LoadBotNames()
    {
        poolCount = 0;

        char path[520];
        if (BotsPath(nameFile, path, sizeof(path)))
        {
            const int loaded = ReadNameFile(path);
            if (loaded < 0)
            {
                WriteNameFile(path);
            }
            else
            {
                ::console::Print("bots: %d names loaded from %s\n", loaded, path);
            }
        }

        preferredCount = poolCount;
        for (const char* name : bakedNames)
        {
            if (!IsPooled(name))
            {
                namePool[poolCount++] = name;
            }
        }
        if (preferredCount == 0)
        {
            preferredCount = poolCount;
        }
        BotLog("names: %d preferred, %d in the pool", preferredCount, poolCount);
    }

    static int namePerm[fileNameMax + bakedNameCount];

    static void BuildNamePermutation()
    {
        for (int i = 0; i < preferredCount; ++i)
        {
            namePerm[i] = i;
        }
        for (int i = preferredCount - 1; i > 0; --i)
        {
            const int j = static_cast<int>(NextRand() % static_cast<unsigned int>(i + 1));
            const int tmp = namePerm[i];
            namePerm[i] = namePerm[j];
            namePerm[j] = tmp;
        }
    }


    struct BotLevel
    {
        static constexpr int min = 4;
        static constexpr int max = 67;
    };

    static int RollRank()
    {
        return BotLevel::min - 1 + static_cast<int>(NextRand() % static_cast<unsigned int>(BotLevel::max - BotLevel::min + 1));
    }


    static int RollPrestige()
    {
        return 0;
    }


    Identity IdentityFor(int ordinal)
    {
        if (ordinal < 0)
        {
            ordinal = 0;
        }

        const unsigned int id = static_cast<unsigned int>(namePerm[ordinal % preferredCount]);

        Identity identity = {};
        identity.name = namePool[id];
        identity.rank = RollRank();
        identity.prestige = RollPrestige();
        return identity;
    }

    static int PickUntakenName(int first, int count, const char* const* takenNames, int takenCount)
    {
        if (count <= 0)
        {
            return -1;
        }

        const unsigned int start = NextRand() % static_cast<unsigned int>(count);
        for (int step = 0; step < count; ++step)
        {
            const int candidate = first + static_cast<int>((start + static_cast<unsigned int>(step))
                                                           % static_cast<unsigned int>(count));
            bool isTaken = false;
            for (int i = 0; i < takenCount; ++i)
            {
                if (takenNames[i] && _stricmp(takenNames[i], namePool[candidate]) == 0)
                {
                    isTaken = true;
                    break;
                }
            }
            if (!isTaken)
            {
                return candidate;
            }
        }
        return -1;
    }

    Identity RollIdentity(const char* const* takenNames, int takenCount)
    {
        int chosen = PickUntakenName(0, preferredCount, takenNames, takenCount);
        if (chosen < 0)
        {
            chosen = PickUntakenName(preferredCount, poolCount - preferredCount, takenNames, takenCount);
        }
        if (chosen < 0)
        {
            chosen = static_cast<int>(NextRand() % static_cast<unsigned int>(poolCount));
        }

        Identity identity = {};
        identity.name = namePool[chosen];
        identity.rank = RollRank();
        identity.prestige = RollPrestige();
        return identity;
    }

    void LoadIdentities()
    {
        LoadBotNames();
        BuildNamePermutation();
    }
}
