/* 第一、二阶段：基础配置和数据结构 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#define MAX_NAME_LEN 100
#define MAX_ARTIST_LEN 100
#define MAX_ALBUM_LEN 100

typedef struct Song {
    char name[MAX_NAME_LEN], artist[MAX_ARTIST_LEN], album[MAX_ALBUM_LEN];
} Song;
typedef struct ListNode {
    Song song;
    struct ListNode *next;
} ListNode;
typedef struct QueueNode {
    Song song;
    struct QueueNode *next;
} QueueNode;
typedef struct Queue {
    QueueNode *front, *rear;
    int size;
} Queue;
typedef struct StackNode {
    Song song;
    struct StackNode *next;
} StackNode;
typedef struct Stack {
    StackNode *top;
    int size;
} Stack;

static void showSong(Song s) {
    printf("%s | %s | %s\n", s.name, s.artist, s.album);
}

/* 超长行整体丢弃，避免剩余字符被当成下一次菜单选择。 */
static int readLine(const char *prompt, char *out, int capacity) {
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(out, capacity, stdin)) return 0;
        size_t n = strcspn(out, "\r\n");
        if (!out[n]) {
            int c = getchar();
            if (c != EOF && c != '\n') {
                while (c != EOF && c != '\n') c = getchar();
                printf("输入过长，最多 %d 字节。\n", capacity-1);
                continue;
            }
        }
        out[n] = 0;
        return 1;
    }
}

/* 第三阶段：单链表。按名称查找时取第一个匹配项。 */
ListNode *createListNode(Song song) {
    ListNode *node = malloc(sizeof *node);
    if (!node) { puts("内存分配失败"); return NULL; }
    node->song = song;
    node->next = NULL;
    return node;
}

void addSongToList(ListNode **head, Song song) {
    if (!head || !song.name[0]) return;
    while (*head) head = &(*head)->next;
    *head = createListNode(song);
    if (*head) puts("添加成功");
}

ListNode *findSongInList(ListNode *head, const char *name) {
    if (!name) return NULL;
    while (head && strcmp(head->song.name, name)) head = head->next;
    return head;
}

int deleteSongFromList(ListNode **head, const char *name) {
    if (!head || !name) return 0;
    /* 指向待删除节点的入口，首节点与中间节点可统一处理。 */
    while (*head && strcmp((*head)->song.name, name)) head = &(*head)->next;
    if (!*head) return 0;
    ListNode *old = *head;
    *head = old->next;
    free(old);
    return 1;
}

void displayAllSongs(ListNode *head) {
    if (!head) { puts("歌曲列表为空"); return; }
    puts("序号  歌曲名称 | 歌手 | 专辑");
    int i = 1;
    for (; head; head = head->next) {
        printf("%d. ", i++);
        showSong(head->song);
    }
}

int modifySongInList(ListNode *head, const char *name) {
    ListNode *node = findSongInList(head, name);
    if (!node) return 0;
    showSong(node->song);
    puts("直接回车保留原值");
    Song s = {"","",""};
    if (!readLine("新名称：", s.name, sizeof s.name) ||
        !readLine("新歌手：", s.artist, sizeof s.artist) ||
        !readLine("新专辑：", s.album, sizeof s.album)) return 0;
    if (s.name[0]) strcpy(node->song.name, s.name);
    if (s.artist[0]) strcpy(node->song.artist, s.artist);
    if (s.album[0]) strcpy(node->song.album, s.album);
    return 1;
}

void sortSongsByName(ListNode **head) {
    if (!head || !*head) return;
    ListNode *end = NULL;
    int changed;
    do {
        changed = 0;
        ListNode *p = *head;
        while (p->next != end) {
            if (strcmp(p->song.name, p->next->song.name) > 0) {
                Song temp = p->song;
                p->song = p->next->song;
                p->next->song = temp;
                changed = 1;
            }
            p = p->next;
        }
        end = p;
    } while (changed);
}

/* 第四阶段：队尾入队、队头出队。按值复制，曲库删歌后仍可播放。 */
void initQueue(Queue *q) {
    if (q) *q = (Queue){0};
}

int enqueue(Queue *q, Song song) {
    if (!q) return 0;
    QueueNode *node = malloc(sizeof *node);
    if (!node) return 0;
    node->song = song;
    node->next = NULL;
    if (q->rear) q->rear->next = node;
    else q->front = node;
    q->rear = node;
    q->size++;
    return 1;
}

int dequeue(Queue *q, Song *out) {
    if (!q || !q->front || !out) return 0;
    QueueNode *old = q->front;
    *out = old->song;
    q->front = old->next;
    if (!q->front) q->rear = NULL;
    q->size--;
    free(old);
    return 1;
}

void displayQueue(Queue *q) {
    if (!q || !q->front) { puts("播放队列为空"); return; }
    printf("待播放 %d 首，队首在前\n", q->size);
    for (QueueNode *p = q->front; p; p = p->next) showSong(p->song);
}

void clearQueue(Queue *q) {
    Song s;
    while (dequeue(q, &s)) {}
}

/* 第五阶段：栈顶为最近一次播放。 */
void initStack(Stack *s) {
    if (s) *s = (Stack){0};
}

int push(Stack *s, Song song) {
    if (!s) return 0;
    StackNode *node = malloc(sizeof *node);
    if (!node) return 0;
    node->song = song;
    node->next = s->top;
    s->top = node;
    s->size++;
    return 1;
}

int pop(Stack *s, Song *out) {
    if (!s || !out || !s->top) return 0;
    StackNode *old = s->top;
    *out = old->song;
    s->top = old->next;
    free(old);
    s->size--;
    return 1;
}

void displayStack(Stack *s) {
    if (!s || !s->top) { puts("播放历史为空"); return; }
    printf("播放历史 %d 首，最近播放在前\n", s->size);
    for (StackNode *p = s->top; p; p = p->next) showSong(p->song);
}

void clearStack(Stack *s) {
    Song song;
    while (pop(s, &song)) {}
}

/* 第六阶段：输入、计数、随机选择和洗牌 */
Song inputSong(void) {
    Song song = {"","",""};
    if (!readLine("歌曲名称：", song.name, sizeof song.name)) return (Song){"","",""};
    if (!song.name[0]) { puts("歌名不能为空"); return song; }
    if (!readLine("歌手：", song.artist, sizeof song.artist) ||
        !readLine("专辑：", song.album, sizeof song.album)) return (Song){"","",""};
    return song;
}

int getListLength(ListNode *head) {
    int n = 0;
    for (; head; head = head->next) n++;
    return n;
}

ListNode *getRandomSong(ListNode *head) {
    int n = getListLength(head);
    if (!n) return NULL;
    int index = rand() % n;
    while (index--) head = head->next;
    return head;
}

void shuffleQueue(Queue *q) {
    if (!q || q->size < 2) { puts("至少需要两首歌"); return; }
    /* Fisher-Yates：借助指针数组随机访问，交换歌曲，保留原队列节点。 */
    QueueNode **nodes = calloc(q->size, sizeof *nodes);
    if (!nodes) { puts("内存不足，队列保持原样"); return; }
    int n = 0;
    for (QueueNode *p = q->front; p; p = p->next) nodes[n++] = p;
    for (int i = n-1; i > 0; i--) {
        int j = rand() % (i+1);
        Song tmp = nodes[i]->song;
        nodes[i]->song = nodes[j]->song;
        nodes[j]->song = tmp;
    }
    free(nodes);
    puts("已随机打乱播放队列");
}

/* 第七阶段：菜单 */
void showMainMenu(void) {
    puts("\n========== 音乐播放器 ==========\n1. 歌曲管理\n2. 播放队列管理\n3. 播放历史查看\n4. 播放队首歌曲\n5. 从曲库随机播放\n0. 退出程序");
}
void showSongMenu(void) {
    puts("\n========== 歌曲管理 ==========\n1. 添加歌曲\n2. 删除歌曲\n3. 修改歌曲\n4. 查询歌曲\n5. 显示所有歌曲\n6. 按名称排序\n0. 返回主菜单");
}
void showQueueMenu(void) {
    puts("\n========== 播放队列 ==========\n1. 添加歌曲到播放队列\n2. 显示播放队列\n3. 清空播放队列\n4. 随机打乱播放队列\n0. 返回主菜单");
}

static int choice(void) {
    char line[32];
    if (!readLine("请选择：", line, sizeof line)) return 0;
    if (strlen(line) != 1 || line[0] < '0' || line[0] > '9') return -1;
    return line[0]-'0';
}

static void manageSongs(ListNode **head) {
    char name[MAX_NAME_LEN];
    for (;;) {
        showSongMenu();
        int op = choice();
        if (op >= 2 && op <= 4 && !readLine("歌曲名称：", name, sizeof name)) return;
        switch (op) {
        case 0: return;
        case 1: addSongToList(head, inputSong()); break;
        case 2: puts(deleteSongFromList(head, name) ? "删除成功" : "未找到歌曲"); break;
        case 3: puts(modifySongInList(*head, name) ? "修改成功" : "未完成修改"); break;
        case 4: {
            ListNode *p = findSongInList(*head, name);
            if (p) showSong(p->song);
            else puts("未找到歌曲");
            break;
        }
        case 5: displayAllSongs(*head); break;
        case 6: sortSongsByName(head); displayAllSongs(*head); break;
        default: puts("无效的选择");
        }
    }
}

static void manageQueue(ListNode *head, Queue *q) {
    char name[MAX_NAME_LEN];
    for (;;) {
        showQueueMenu();
        switch (choice()) {
        case 0: return;
        case 1: {
            if (!readLine("歌曲名称：", name, sizeof name)) return;
            ListNode *p = findSongInList(head, name);
            if (!p) puts("未找到歌曲");
            else puts(enqueue(q, p->song) ? "已加入队列" : "内存不足");
            break;
        }
        case 2: displayQueue(q); break;
        case 3: clearQueue(q); puts("队列已清空"); break;
        case 4: shuffleQueue(q); break;
        default: puts("无效的选择");
        }
    }
}

/* 第八阶段：按文档模拟播放，统一记录历史。 */
static void play(Song song, Stack *history) {
    printf("正在播放：");
    showSong(song);
    puts("播放完成！");
    if (!push(history, song)) puts("内存不足，本次历史未保存");
}

int main(void) {
#ifdef _WIN32
    UINT inputCP = GetConsoleCP(), outputCP = GetConsoleOutputCP();
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    ListNode *head = NULL;
    Queue queue;
    Stack history;
    initQueue(&queue);
    initStack(&history);
    srand((unsigned)time(NULL));
    for (;;) {
        showMainMenu();
        int op = choice();
        if (!op) break;
        Song song;
        switch (op) {
        case 1: manageSongs(&head); break;
        case 2: manageQueue(head, &queue); break;
        case 3: displayStack(&history); break;
        case 4:
            if (dequeue(&queue, &song)) play(song, &history);
            else puts("播放队列为空");
            break;
        case 5: {
            ListNode *p = getRandomSong(head);
            if (p) play(p->song, &history);
            else puts("歌曲列表为空");
            break;
        }
        default: puts("无效的选择");
        }
    }
    while (head) {
        ListNode *old = head;
        head = head->next;
        free(old);
    }
    clearQueue(&queue);
    clearStack(&history);
    puts("感谢使用！");
#ifdef _WIN32
    fflush(stdout);
    SetConsoleCP(inputCP);
    SetConsoleOutputCP(outputCP);
#endif
    return 0;
}

