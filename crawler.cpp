#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <string>
using namespace std;

const int MAX_DEPTH = 2;
const int MAX_LINKS = 10;
int totalLinksVisited = 0;

const int HASH_SIZE = 1000;

class URLHashTable
{
private:
    struct Node
    {
        char url[300];
        Node *next;
    };

    Node *table[HASH_SIZE];

    int hash(const char *str)
    {
        unsigned long hash = 5381;
        int c;
        while ((c = *str++))
            hash = ((hash << 5) + hash) + c;
        return hash % HASH_SIZE;
    }

public:
    URLHashTable()
    {
        for (int i = 0; i < HASH_SIZE; ++i)
        {
            table[i] = nullptr;
        }
    }

    bool exists(const char *url)
    {
        int index = hash(url);
        Node *current = table[index];
        while (current != nullptr)
        {
            if (strcmp(current->url, url) == 0)
            {
                return true;
            }
            current = current->next;
        }
        return false;
    }

    void insert(const char *url)
    {
        if (exists(url))
            return;

        int index = hash(url);
        Node *newNode = new Node;
        strcpy(newNode->url, url);
        newNode->next = table[index];
        table[index] = newNode;
    }
};

URLHashTable visitedUrls;

bool startsWith(const char *str, const char *prefix)
{
    while (*prefix)
    {
        if (*str++ != *prefix++)
            return false;
    }
    return true;
}

bool isHtmlFile(const char *url)
{
    const char *disallowedExtensions[] = {
        ".js", ".css", ".jpg", ".jpeg", ".png", ".gif", ".pdf",
        ".svg", ".ico", ".mp4", ".mp3", ".webp", ".zip", ".exe",
        ".woff", ".woff2", ".ttf", ".eot", ".otf"};
    int numExtensions = sizeof(disallowedExtensions) / sizeof(disallowedExtensions[0]);

    int urlLen = strlen(url);
    for (int i = 0; i < numExtensions; ++i)
    {
        const char *ext = disallowedExtensions[i];
        int extLen = strlen(ext);
        if (urlLen >= extLen && strcmp(url + urlLen - extLen, ext) == 0)
        {
            return false;
        }
    }
    return true;
}

void extractLinks(const char *fileName, char links[][300], int &count)
{
    count = 0;
    ifstream file(fileName);
    if (!file)
        return;

    string line;
    while (getline(file, line))
    {
        const char *start = line.c_str();
        while ((start = strstr(start, "href=\"")) != nullptr)
        {
            start += 6;
            const char *end = strchr(start, '"');
            if (end != nullptr)
            {
                int len = end - start;
                if (len < 300 && startsWith(start, "http") && isHtmlFile(start))
                {
                    strncpy(links[count], start, len);
                    links[count][len] = '\0';
                    count++;
                    if (count >= 100)
                        return;
                }
                start = end;
            }
        }
    }
}

struct WordArray
{
    char **words;
    int size;
    int capacity;

    WordArray() : words(nullptr), size(0), capacity(0) {}

    void push_back(const char *word)
    {
        if (size >= capacity)
        {
            capacity = (capacity == 0) ? 1 : capacity * 2;
            char **newWords = new char *[capacity];
            for (int i = 0; i < size; ++i)
            {
                newWords[i] = words[i];
            }
            delete[] words;
            words = newWords;
        }
        words[size] = new char[strlen(word) + 1];
        strcpy(words[size], word);
        size++;
    }

    ~WordArray()
    {
        for (int i = 0; i < size; ++i)
        {
            delete[] words[i];
        }
        delete[] words;
    }
};

const char *stopWords[] = {
    "the", "is", "and", "a", "to", "of", "in", "that", "it", "you",
    "for", "on", "with", "as", "this", "by", "at", "be", "are", "was",
    "but", "not", "or", "an", "if", "from", "which", "all", "we", "their",
    "there", "what", "so", "up", "out", "about", "who", "get", "can", "do",
    "my", "me", "your", "he", "she", "they", "them", "his", "her", "its",
    "our", "us", "theirs", "hers", "yours", "mine", "one", "two", "three",
    "four", "five", "six", "seven", "eight", "nine", "ten"};

const int stopWordsCount = sizeof(stopWords) / sizeof(stopWords[0]);

bool isStopWord(const char *word)
{
    for (int i = 0; i < stopWordsCount; ++i)
    {
        if (strcmp(word, stopWords[i]) == 0)
        {
            return true;
        }
    }
    return false;
}

void stripHtmlTagsAndExtractWords(const string &html, WordArray &wordArray)
{
    bool inTag = false;
    char currentWord[100];
    int currentWordLen = 0;

    for (size_t i = 0; i < html.length(); ++i)
    {
        char c = html[i];

        if (c == '<')
        {
            inTag = true;
            if (currentWordLen > 0)
            {
                currentWord[currentWordLen] = '\0';
                if (!isStopWord(currentWord))
                {
                    wordArray.push_back(currentWord);
                }
                currentWordLen = 0;
            }
        }
        else if (c == '>')
        {
            inTag = false;
        }
        else if (!inTag && (isalnum(c) || c == '\''))
        {
            currentWord[currentWordLen++] = tolower(c);
        }
        else if (currentWordLen > 0 && !isalnum(c) && c != '\'')
        {
            currentWord[currentWordLen] = '\0';
            if (!isStopWord(currentWord))
            {
                wordArray.push_back(currentWord);
            }
            currentWordLen = 0;
        }
    }
}

void findKeywordFrequency(const WordArray &wordArray, char *mostFrequent, int &frequency)
{
    int maxCount = 0;
    mostFrequent[0] = '\0';

    if (wordArray.size == 0)
        return;

    for (int i = 0; i < wordArray.size; ++i)
    {
        int count = 1;
        for (int j = i + 1; j < wordArray.size; ++j)
        {
            if (strcmp(wordArray.words[i], wordArray.words[j]) == 0)
            {
                count++;
            }
        }
        if (count > maxCount)
        {
            maxCount = count;
            strcpy(mostFrequent, wordArray.words[i]);
        }
    }
    frequency = maxCount;
}

void writeKeywordToFile(const char *url, const char *keyword, int frequency, const char *folderName)
{
    char filePath[500];
    sprintf(filePath, "%s/keywords.txt", folderName);

    ofstream outFile(filePath, ios::app);
    if (outFile)
    {
        outFile << url << ": " << keyword << " (appears " << frequency << " times)" << endl;
    }
}

void crawl(const char *url, int depth, const char *folderName)
{
    if (depth > MAX_DEPTH || totalLinksVisited >= MAX_LINKS)
        return;

    if (visitedUrls.exists(url))
    {
        cout << "Skipping already visited: " << url << endl;
        return;
    }

    visitedUrls.insert(url);
    totalLinksVisited++;

    cout << "Crawling (" << depth << "): " << url << endl;

    char filePath[500];
    sprintf(filePath, "%s/File_%d.html", folderName, totalLinksVisited);

    char command[600];
    sprintf(command, "wget \"%s\" -O \"%s\"", url, filePath);
    system(command);

    char links[100][300];
    int linkCount = 0;
    extractLinks(filePath, links, linkCount);

    ifstream htmlFile(filePath);
    string htmlContent((istreambuf_iterator<char>(htmlFile)), istreambuf_iterator<char>());

    WordArray wordArray;
    stripHtmlTagsAndExtractWords(htmlContent, wordArray);

    char mostFrequent[100] = {0};
    int frequency = 0;
    findKeywordFrequency(wordArray, mostFrequent, frequency);

    if (strlen(mostFrequent) > 0)
    {
        cout << "Keyword for " << url << ": " << mostFrequent << " (appears " << frequency << " times)" << endl;
        writeKeywordToFile(url, mostFrequent, frequency, folderName);
    }

    for (int i = 0; i < linkCount; ++i)
    {
        crawl(links[i], depth + 1, folderName);
    }
}

void searchKeyword(const char *keyword, const char *folderName)
{
    char indexFilePath[500];
    sprintf(indexFilePath, "%s/keywordIndex.txt", folderName);
    ofstream indexFile(indexFilePath, ios::trunc);

    char keywordsFilePath[500];
    sprintf(keywordsFilePath, "%s/keywords.txt", folderName);
    ifstream keywordsFile(keywordsFilePath);
    if (!keywordsFile)
    {
        cout << "Keywords file not found. Run crawl first." << endl;
        return;
    }

    cout << "Search results for keyword '" << keyword << "':" << endl;
    bool found = false;

    string line;
    char lowerKeyword[100];
    strcpy(lowerKeyword, keyword);
    for (int i = 0; lowerKeyword[i]; i++)
    {
        lowerKeyword[i] = tolower(lowerKeyword[i]);
    }

    while (getline(keywordsFile, line))
    {
        string lowerLine = line;
        for (char &c : lowerLine)
        {
            c = tolower(c);
        }

        if (lowerLine.find(lowerKeyword) != string::npos)
        {
            size_t urlEnd = line.find(": ");
            if (urlEnd != string::npos)
            {
                string url = line.substr(0, urlEnd);
                ofstream indexFile(indexFilePath, ios::app);
                if (indexFile)
                {
                    indexFile << keyword << " → " << url << endl;
                }
                cout << keyword << " → " << url << endl;
                found = true;
            }
        }
    }

    if (!found)
    {
        cout << "No URLs found for the keyword: " << keyword << endl;
    }
}

int main(int argc, char *argv[])
{
    if (argc != 3 && argc != 4)
    {
        cout << "Usage: " << argv[0] << " <URL> <FolderName> [<Keyword>]" << endl;
        return 1;
    }

    const char *url = argv[1];
    const char *folder = argv[2];

    char mkdirCommand[100];
    sprintf(mkdirCommand, "mkdir -p \"%s\"", folder);
    system(mkdirCommand);

    crawl(url, 0, folder);

    cout << "Total Unique HTML Links Visited: " << totalLinksVisited << endl;

    if (argc == 4)
    {
        const char *keyword = argv[3];
        searchKeyword(keyword, folder);
    }

    return 0;
}
