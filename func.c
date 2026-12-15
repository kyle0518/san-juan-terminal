#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include<stdio.h>
#include<stdint.h>
#include<stdlib.h>
#include<time.h>
#include<string.h>
#include<termios.h>

#include <unistd.h>
#include <stdarg.h>
#include "ui.h"
#include"conio.h"

void main_menu(void)
{	
	//clear screen 
	clear_screen();
	
	puts("---------------------------------------------------------------");
	puts("_______  _______  _       _________          _______  _       ");
	puts("(  ____ \\(  ___  )( (    /|\\__    _/|\\     /|(  ___  )( (    /|");
	puts("| (    \\/| (   ) ||  \\  ( |   )  (  | )   ( || (   ) ||  \\  ( |");
	puts("| (_____ | (___) ||   \\ | |   |  |  | |   | || (___) ||   \\ | |");
	puts("(_____  )|  ___  || (\\ \\) |   |  |  | |   | ||  ___  || (\\ \\) |");
	puts("      ) || (   ) || | \\   |   |  |  | |   | || (   ) || | \\   |");
	puts("/\\____) || )   ( || )  \\  ||\\_)  )  | (___) || )   ( || )  \\  |");
	puts("\\_______)|/     \\||/    )_)(____/   (_______)|/     \\||/    )_)");
	puts("---------------------------------------------------------------");
	puts("");
	puts("                           1. Play                               ");
	puts("                          2. Options                             ");
	puts("                        3. Introduction                          ");
	puts("                           0. Exit                               ");
	return;
}

void bye(void){
	clear_screen();
	puts(" ______            _______ ");
	puts("(  ___ \\ |\\     /|(  ____ \\");
	puts("| (   ) )( \\   / )| (    \\/");
	puts("| (__/ /  \\ (_) / | (__    ");
	puts("|  __ (    \\   /  |  __)   ");
	puts("| (  \\ \\    ) (   | (      ");
	puts("| )___) )   | |   | (____/\\");
	puts("|/ \\___/    \\_/   (_______/");
	
	return;
}

int32_t initList( sList *pList )
{
    if( pList == NULL )
    {
        printf( "%s(%d) %s: NULL pointer!\n", __FILE__, __LINE__, __func__ );
        return -1;
    }
    
    pList -> size = 0;
    pList -> pHead = NULL; 
    pList -> pTail = NULL; 
    
    return 0;
}

void delAllNode(sList *pList)
{
	if( pList == NULL )
   	{
        printf( "%s(%d) %s: NULL pointer!\n", __FILE__, __LINE__, __func__ );
        	return;
    	} 
    
	sListNode *pNode = pList->pHead;
	sListNode *pNextNode = NULL;
	while(pNode){
		pNextNode = pNode->pNext;
		free( pNode );
		pNode = pNextNode;
	}
	pList -> size = 0;
	pList -> pHead = NULL;
	pList -> pTail = NULL;
	return;
}

int32_t addNode(sList *pList, int32_t val)
{
    if( pList == NULL )
    {
        printf( "%s(%d) %s: NULL pointer!\n", __FILE__, __LINE__, __func__ );
        return -1;
    }    
    
    //printf("%d\n", val);
    
    sListNode *pNewNode = calloc( 1, sizeof( sListNode ) );
    if (!pNewNode) {
        fputs("Cannot allocate a card.\n", stderr);
        exit(EXIT_FAILURE);
    }
    pNewNode -> data = val;
    pNewNode -> pNext = NULL;
    
    if( pList -> size == 0 )
    {
        pList -> pHead = pNewNode;
        pList -> pTail = pNewNode;
        pList -> size++;
        return 0;
    }
    
    sListNode *pNode = pList -> pHead;
    
    if(pNewNode->data >= pList->pHead->data){
    	pList->pHead = pNewNode;
    	pNewNode->pNext = pNode;
    	pList -> size += 1;
    }
    else if(pNewNode->data <= pList->pTail->data){
    	pList->pTail->pNext = pNewNode;
    	pList->pTail = pNewNode;
    	pList -> size += 1;
    }
    else{
    	while(pNode){
    		if(pNode->data >= val && pNode->pNext->data <= val){
    			pNewNode->pNext = pNode->pNext;
    			pNode->pNext = pNewNode;
    			break;
    		}
    		
    		pNode = pNode->pNext;
   	 	}
   	 	pList -> size += 1;
   	}
   	return 0;
}

int32_t getMax(sList *pList)
{
	if(pList -> pHead == NULL || pList -> size == 0){
		return 29;
	}
	return pList->pHead->data;
}

int32_t getMin(sList *pList)
{
	if(pList -> pTail == NULL || pList -> size == 0){
		return 29;
	}
	return pList->pTail->data;
}

int32_t delNode( sList *pList, int32_t val )
{
    // Return 0 if successful removing the element.
    // Return -1 if NULL pointer or not found.
    
    if( pList == NULL )
    {
        printf( "%s(%d) %s: NULL pointer!\n", __FILE__, __LINE__, __func__ );
        return -1;
    } 
    
    if( pList -> size == 0 )
    {
        return -1;
    }
    
    sListNode *pNode = pList -> pHead;
    sListNode *pPreNode = NULL;
    
    if( pNode -> data == val )
    {
        if( pList -> pHead == pList -> pTail )
        {
            free( pList -> pHead );
            pList -> pHead = NULL;
            pList -> pTail = NULL;
        }
        else
        {
            pList -> pHead = pNode -> pNext;
            free( pNode );
        }
        pList -> size -= 1;
        return 0;
    }
        
    while ( pNode != NULL && pNode -> data != val ) 
    { 
        pPreNode = pNode; 
        pNode = pNode -> pNext; 
    } 
    
    if( pNode )
    {
        pPreNode -> pNext = pNode -> pNext;
        
        if( pList -> pTail == pNode )
        {
            pList -> pTail = pPreNode;
        }
        
        free( pNode );
        pList -> size -= 1;
        return 0;
    }
    
    return -1;
}

int32_t getListSize( sList *pList )
{
    return pList -> size;
}

int32_t printList( sList *pList )
{
    if( pList == NULL )
    {
        printf( "%s(%d) %s: NULL pointer!\n", __FILE__, __LINE__, __func__ );
        return -1;
    } 
    
    int32_t counter = 0;
    sListNode *pNode = pList -> pHead;
    
    while( pNode )
    {
        printf( "%d -> ", pNode -> data );
        
        counter++;
        if( counter % 8 == 0 )
        {
            printf( "\n" );
        }
        
        pNode = pNode -> pNext;
    }
    
    printf( "NULL\n" );
    
    return 0;
}

static struct termios old;
static int terminal_changed;

void clear_screen(void)
{
    if (isatty(STDOUT_FILENO)) fputs("\033[H\033[2J", stdout);
}

void initTermios(int echo)
{
    terminal_changed = 0;
    if (tcgetattr(STDIN_FILENO, &old) != 0) return;
    struct termios current = old;
    current.c_lflag &= ~ICANON;
    if (echo) current.c_lflag |= ECHO;
    else current.c_lflag &= ~ECHO;
    current.c_cc[VMIN] = 1;
    current.c_cc[VTIME] = 0;
    terminal_changed = tcsetattr(STDIN_FILENO, TCSANOW, &current) == 0;
}

void resetTermios(void)
{
    if (terminal_changed) tcsetattr(STDIN_FILENO, TCSANOW, &old);
    terminal_changed = 0;
}

static volatile sig_atomic_t interrupted;

static void note_signal(int signal_number)
{
    interrupted = signal_number;
}

int getch_(int echo)
{
    fflush(stdout);
    if (!isatty(STDIN_FILENO)) return getchar();

    // Interrupt a blocked input without leaving the caller's terminal raw.
    struct sigaction handler = {0}, old_int, old_term;
    handler.sa_handler = note_signal;
    sigemptyset(&handler.sa_mask);
    interrupted = 0;
    int catch_int = sigaction(SIGINT, &handler, &old_int) == 0;
    int catch_term = sigaction(SIGTERM, &handler, &old_term) == 0;
    initTermios(echo);
    int ch = interrupted ? EOF : getchar();
    resetTermios();
    if (catch_int) sigaction(SIGINT, &old_int, NULL);
    if (catch_term) sigaction(SIGTERM, &old_term, NULL);
    if (interrupted) raise(interrupted);
    return ch;
}

int getch(void) { return getch_(0); }
int getche(void) { return getch_(1); }

const char *const role_names[] = {"Builder", "Councillor", "Producer", "Prospector", "Trader"};
const char *const level_names[] = {"Normal", "Easy", "Practice", "Expert", "Tactical"};
const char *const card_names[] = {
    "Indigo plant", "Sugar mill", "Tobacco storage", "Coffee roaster", "Silver smelter",
    "Tower", "Chapel", "Smithy", "Poor house", "Black market", "Crane", "Carpenter",
    "Quarry", "Well", "Aqueduct", "Market stand", "Market hall", "Trading post",
    "Archive", "Prefecture", "Gold mine", "Library", "Statue", "Victory column",
    "Hero", "Guild hall", "City hall", "Triumphal arch", "Palace"
};

static const char *const role_help[] = {
    "Each player may build once. You pay one card less.",
    "Each keeps one of two cards. You get three extra choices.",
    "Each may stock a factory. You can stock one more.",
    "Only you draw a card. All Gold mines are then checked.",
    "Each may sell one good. You can sell one more."
};
static const char *const effects[] = {
    "Produces indigo.", "Produces sugar.", "Produces tobacco.", "Produces coffee.",
    "Produces silver.", "Keep up to 12 cards instead of 7 between rounds.",
    "Donate one card before the hand limit each round for 1 VP.",
    "Reduce the price of each production building by one.",
    "Draw one card if you have 0 or 1 left after building and Carpenter.",
    "Pay with up to two stored goods. Each replaces one payment card.",
    "Replace a building other than Crane. Deduct its cost; lose its power and stock.",
    "Draw one card after building another city building.",
    "Reduce the price of each city building by one.",
    "Draw one card after stocking at least two factories.",
    "Stock one extra factory during production.",
    "Draw one card after selling at least two goods.",
    "Draw one card after selling at least one good.",
    "Sell one extra good during trading.",
    "Councillor: combine the new cards with your hand before discarding.",
    "Councillor: keep one more card than usual.",
    "After Prospector, keep one of four if all four printed costs differ.",
    "Double one role privilege per round. You can save it for your second pick.",
    "Monument. Counts toward Triumphal arch.", "Monument. Counts toward Triumphal arch.",
    "Monument. Counts toward Triumphal arch.", "Score 2 VP per production building.",
    "Score 1 VP per city building, including City hall.",
    "Score 4, 6 or 8 VP for 1, 2 or 3 monuments.",
    "Extra VP: one per four points from all other scoring sources."
};

enum { EVENTS = 16, LINE = 120 };
static struct {
    Table *active;
    char history[EVENTS][LINE];
    int written, leaving;
} ui;

void ui_begin(Table *t)
{
    memset(&ui, 0, sizeof(ui));
    ui.active = t;
}

void ui_end(void)
{
    memset(&ui, 0, sizeof(ui));
}

int quitting(void)
{
    return ui.leaving || feof(stdin) || ferror(stdin);
}

void ui_record(const Table *t, int seat, const char *format, ...)
{
    if (t->settings.demo || ui.active != t || quitting()) return;
    char *line = ui.history[ui.written++ % EVENTS];
    int prefix = snprintf(line, LINE, "R%d P%d: ", t->round, seat + 1);
    va_list args;
    va_start(args, format);
    vsnprintf(line + prefix, LINE - prefix, format, args);
    va_end(args);
}

static void recent(int count)
{
    int start = ui.written > count ? ui.written - count : 0;
    for (int i = start; i < ui.written; i++) puts(ui.history[i % EVENTS]);
}

void show_history(void)
{
    puts("RECENT ACTIONS | last 16 public events");
    if (!ui.written) puts("No actions yet.");
    recent(EVENTS);
}

static void show_scores(const Table *t)
{
    puts("SCORE BREAKDOWN    Base  Chapel  Guild  City  Arch  Palace    VP  Tie");
    for (int i = 0; i < t->settings.players; i++) {
        const Player *p = &t->player[i];
        Score s = score_breakdown(p);
        printf("P%d %14s %5d %7d %6d %5d %5d %7d %5d %4d\n", i + 1,
               i ? "CPU" : "You", s.printed, s.chapel, s.guild, s.city, s.arch,
               s.palace, s.total, p->hand.size + goods_count(p));
    }
    puts("Tie = hand + stored goods. Equal scores and equal reserves share the win.");
}

static void short_key(int position, char label[12])
{
    if (position < 10) snprintf(label, 12, "%d", position);
    else if (position <= 35) snprintf(label, 12, "%c", 'a' + position - 10);
    else snprintf(label, 12, ":%u", (unsigned)position);
}

static void town(const Player *p)
{
    for (int j = 0; j < p->built; j++) {
        char label[12];
        short_key(j + 1, label);
        int id = p->buildings[j];
        printf("(%s) %-16s %-3s  ", label, card_names[id],
               id > SILVER_SMELTER ? "" : (p->goods[j] < 0 ? "[ ]" : "[+]"));
        if ((j + 1) % 3 == 0 || j + 1 == p->built) puts("");
    }
}

void print_hand(const sList *hand, const uint8_t *values)
{
    int index = 0;
    for (const sListNode *n = hand->pHead; n; n = n->pNext) {
        char label[12], entry[48];
        short_key(++index, label);
        snprintf(entry, sizeof(entry), "(%s)[%s{%u}]", label, card_names[n->data], values[n->data]);
        printf("%-26s", entry);
        if (index % 3 == 0 || !n->pNext) puts("");
    }
    if (!index) puts("(empty)");
}

void show_drawn(const sList *cards, int keep)
{
    printf("DRAWN CARDS | keep %d more\n", keep < cards->size ? keep : cards->size);
    int index = 0;
    for (const sListNode *n = cards->pHead; n; n = n->pNext) {
        int id = n->data;
        char vp[20];
        if (points[id]) snprintf(vp, sizeof(vp), "%u VP", points[id]);
        else snprintf(vp, sizeof(vp), "bonus VP");
        printf("(%d) %-16s  cost %d   %s\n", ++index,
               card_names[id], cost[id], vp);
        printf("    %s\n", effects[id]);
    }
}

static void describe_card(int id)
{
    printf("%s | %s | printed cost %u | %u base VP\n%s\n", card_names[id],
           id <= SILVER_SMELTER ? "Production" : "City", cost[id], points[id], effects[id]);
}

static void prices_now(const Table *t)
{
    const uint8_t *price = prices[t->market];
    printf("Market: Indigo %d | Sugar %d | Tobacco %d | Coffee %d | Silver %d\n",
           price[0], price[1], price[2], price[3], price[4]);
}

void show_table(const Table *t)
{
    if (t->settings.demo || quitting()) return;
    clear_screen();
    printf("SANJUAN   Round %d  |  Governor P%d  |  %s  |  Supply %d  Discard %d\n",
           t->round, t->governor + 1, level_names[t->settings.difficulty],
           t->supply.size - t->supply.next, t->supply.discard.size);
    if (t->role == -2) puts(t->round == 1 ? "Opening draw | Keep four cards" : "Round upkeep | Chapel and hand limit");
    else printf("Pick %d/%d | P%d %s%s\n", t->step + 1,
           t->settings.players == 2 ? 3 : t->settings.players, t->leader + 1,
           t->role < 0 ? "chooses a role" : role_names[t->role],
           t->leader_bonus == 2 ? " (Library)" : "");
    puts("Available roles:");
    for (int i = 0; i < 5; i++) if (t->available[i]) printf("(%d)%s  ", i + 1, role_names[i]);
    puts("");
    prices_now(t);
    puts("Seat       VP    Built    Hand   Stock   Chapel");
    for (int i = 0; i < t->settings.players; i++) {
        const Player *p = &t->player[i];
        printf("P%d %-5s %4d    %2d/12    %3d     %3d      %3d\n", i + 1, i ? "CPU" : "You",
               score_breakdown(p).total, p->built, p->hand.size, goods_count(p), p->chapel);
    }
    puts("YOUR TOWN  [ ] empty   [+] stocked");
    town(&t->player[0]);
    puts("HAND  {printed cost}");
    print_hand(&t->player[0].hand, cost);
    recent(2);
    puts("[?] Help  [/] Card  [@] Town  [!] History  [=] Scores  [Q] Leave");
}

static void help(void)
{
    puts("HOW TO PLAY");
    puts("Choose a role, then resolve its action starting with the chooser.");
    for (int i = 0; i < 5; i++) printf("%-11s %s\n", role_names[i], role_help[i]);
    puts("A player reaching 12 buildings ends the game AFTER everyone may build.");
    puts("Most VP wins. The first player to reach 12 does not automatically win.");
    puts("Keys 1-9 and a-z select positions 1-35. For higher numbers type :36 Enter.");
    puts("0 skips an optional action or cancels a card payment; n declines confirmation.");
    puts("/ inspects your hand. @ inspects any public town. ! shows the action log.");
    puts("= explains scores. Q asks to leave. Esc leaves at the end of a round.");
}

static int read_choice(int min, int max, int shortcuts);

static int read_key(void)
{
    while (!quitting()) {
        int ch = getch();
        if (!ui.active || ch == EOF) return ch;
        if (ch == '?') help();
        else if (ch == '!') show_history();
        else if (ch == '=') show_scores(ui.active);
        else if (ch == '/') {
            const sList *hand = &ui.active->player[0].hand;
            if (hand->size) {
                puts("Inspect your hand: select a card or 0 to return.");
                int choice = read_choice(0, hand->size, 0);
                if (choice > 0) describe_card(card_at(hand, choice - 1));
            } else puts("Your hand is empty.");
        } else if (ch == '@') {
            puts("Inspect town: select a seat or 0 to return.");
            int choice = read_choice(0, ui.active->settings.players, 0);
            if (choice > 0) {
                Player *p = &ui.active->player[choice - 1];
                town(p);
                puts("Inspect a building or press 0 to return.");
                int slot = read_choice(0, p->built, 0);
                if (slot > 0) describe_card(p->buildings[slot - 1]);
            }
        } else if (ch == 'Q') {
            puts("Leave this game without saving? [y] leave  [n] continue");
            int confirm = getch();
            if (confirm == 'y' || confirm == 'Y') {
                ui.leaving = 1;
                return EOF;
            }
        } else return ch;
        if (!quitting()) puts("Resume your previous choice:");
    }
    return EOF;
}

static int read_choice(int min, int max, int shortcuts)
{
    while (!quitting()) {
        int ch = shortcuts ? read_key() : getch();
        if (ch == EOF) break;
        int number = -1;
        if (ch == 27 && !min) return 0;
        if (ch >= '0' && ch <= '9') number = ch - '0';
        else if (ch >= 'a' && ch <= 'z') number = ch - 'a' + 10;
        else if (ch == ':') {
            int valid = 0;
            number = 0;
            while ((ch = getch()) != EOF && ch != '\n' && ch != '\r' && ch != 27) {
                if (ch < '0' || ch > '9' || number > max) valid = -1;
                else if (valid >= 0) {
                    number = number * 10 + ch - '0';
                    valid = 1;
                }
            }
            if (ch == EOF) break;
            if (valid < 1 || ch == 27) number = -1;
        }
        if (number >= min && number <= max) return number;
        printf("Invalid choice. Select %d to %d%s.\n", min, max,
               max > 9 ? " (a = 10)" : "");
    }
    return -1;
}

int choose_number(int min, int max)
{
    return read_choice(min, max, 1);
}

int ui_confirm(const char *question)
{
    puts(question);
    while (!quitting()) {
        int key = read_key();
        if (key == 'y' || key == 'Y') return 1;
        if (key == EOF || key == 'n' || key == 'N' || key == '0' || key == 27) return 0;
        puts("Press y to confirm, n to go back.");
    }
    return 0;
}

void wait_key(void)
{
    if (quitting()) return;
    puts("Press any key to continue...");
    read_key();
}

int ui_round_end(void)
{
    show_table(ui.active);
    puts("This round ends. Press Esc to leave or any other key to continue.");
    int key = read_key();
    return key != EOF && key != 27;
}

void setting(game_setting *set)
{
    const char *message = "";
    while (!quitting()) {
        clear_screen();
        printf("Difficulty: %s\nPlayers: %u\n", level_names[set->difficulty], set->players);
        puts("1. Cycle difficulty  2. More players  3. Fewer players  0. Back");
        puts("Practice / Easy / Normal: classic opponents. Tactical: fast strategy.");
        printf("Expert: search %u sampled worlds per candidate.\n%s\n", set->rollouts, message);
        int key = getch();
        message = "";
        if (key == '0' || key == 27 || key == EOF) return;
        if (key == '1') set->difficulty = (set->difficulty + 1) % LEVELS;
        else if (key == '2') {
            if (set->players < 4) set->players++;
            else message = "The maximum number of players is 4";
        } else if (key == '3') {
            if (set->players > 2) set->players--;
            else message = "The minimum number of players is 2";
        } else message = "Choose 0, 1, 2 or 3.";
    }
}

void intro(void)
{
    clear_screen();
    help();
    wait_key();
}

void end_game(Table *t)
{
    if (!t->settings.demo) clear_screen();
    unsigned winners = winner_mask(t);
    printf("Game over after %d rounds.\n", t->round);
    for (int i = 0; i < t->settings.players; i++) {
        Player *p = &t->player[i];
        printf("Player %d: buildings=%d points=%d hand=%d goods=%d\n",
               i + 1, p->built, score_breakdown(p).total, p->hand.size, goods_count(p));
    }
    printf("Winner(s):");
    for (int i = 0; i < t->settings.players; i++)
        if (winners & (1u << i)) printf(" %d", i + 1);
    puts("");
    if (!t->settings.demo) {
        show_scores(t);
        puts(winners & 1u ? "You are a winner!" : "You were player 1.");
        wait_key();
    }
}

int choose_human_role(Table *t)
{
    while (!quitting()) {
        show_table(t);
        if (library_available(t)) puts("Library is ready: double a privilege this round.");
        puts("Please choose a role:");
        int role = choose_number(1, 5) - 1;
        if (role < 0) return -1;
        if (!t->available[role]) {
            puts("That role is already taken.");
            wait_key();
            continue;
        }
        printf("%s: %s\n", role_names[role], role_help[role]);
        if (ui_confirm("Do you want to choose this role? [y] yes  [n] back")) return role;
    }
    return -1;
}

int choose_human_good(Table *t, roles role, int remaining)
{
    const Player *p = &t->player[0];
    show_table(t);
    printf("%s: up to %d more. Eligible sites:", role_names[role], remaining);
    for (int j = 0; j < p->built; j++) if (eligible_good(p, j, role)) {
        char key[12];
        short_key(j + 1, key);
        printf(" (%s)%s", key, card_names[p->buildings[j]]);
        if (role == TRADER) printf("=%d", prices[t->market][p->buildings[j]]);
    }
    puts("");
    while (!quitting()) {
        puts(role == PRODUCER ? "Choose one empty site or 0 to stop."
                              : "Choose one building to sell from or 0 to stop.");
        int j = choose_number(0, p->built) - 1;
        if (j < 0 || eligible_good(p, j, role)) return j;
        puts("Not eligible. Choose one of the listed sites.");
    }
    return -1;
}

// Payment uses a preview hand; cancelling never spends a real card or good.
static int choose_payment(const Player *p, int due, BuildPlan *plan)
{
    if (p->ability[BLACK_MARKET]) {
        while (plan->goods_used < 2 && plan->goods_used < goods_count(p) && due > 0) {
            printf("Remaining price %d. Stocked sites:", due);
            for (int i = 0; i < p->built; i++) {
                if (p->goods[i] < 0 || (plan->goods_used && plan->goods[0] == i)) continue;
                char key[12];
                short_key(i + 1, key);
                printf(" (%s)%s", key, card_names[p->buildings[i]]);
            }
            puts("\nBlack market: select a good, or 0 to finish with cards.");
            int choice = choose_number(0, p->built);
            if (choice < 0) return 0;
            if (!choice) break;
            int j = choice - 1;
            if (p->goods[j] < 0 || (plan->goods_used && plan->goods[0] == j)) {
                puts("Select an unused good.");
                continue;
            }
            plan->goods[plan->goods_used++] = j;
            due--;
        }
    }
    if (due > p->hand.size - 1) {
        puts("Not enough cards. Payment cancelled; nothing was spent.");
        wait_key();
        return 0;
    }
    if (!due) return 1;
    sList preview = {0};
    for (sListNode *n = p->hand.pHead; n; n = n->pNext) addNode(&preview, n->data);
    delNode(&preview, plan->building);
    while (plan->paid < due) {
        print_hand(&preview, cost);
        printf("Pay %d more card(s). Choose a card, or 0 to cancel construction.\n", due - plan->paid);
        int choice = choose_number(0, preview.size);
        if (choice <= 0) break;
        int id = card_at(&preview, choice - 1);
        plan->cards[plan->paid++] = id;
        delNode(&preview, id);
    }
    delAllNode(&preview);
    return plan->paid == due;
}

static int cheapest_site(const Player *p, int id, int bonus)
{
    int best = INT32_MAX;
    for (int k = -1; k < (p->ability[CRANE] ? p->built : 0); k++) {
        if (!can_afford(p, id, bonus, k)) continue;
        int due = building_cost(p, id, bonus, k);
        if (due < best) best = due;
    }
    return best;
}

int choose_human_build(Table *t, int bonus, BuildPlan *plan)
{
    const Player *p = &t->player[0];
    while (p->hand.size && !quitting()) {
        show_table(t);
        int n = 0, options = 0;
        printf("Buildable (key = lowest price):");
        for (const sListNode *node = p->hand.pHead; node; node = node->pNext) {
            int price = cheapest_site(p, node->data, bonus);
            n++;
            if (price == INT32_MAX) continue;
            char key[12];
            short_key(n, key);
            printf(" (%s)=%d", key, price);
            options++;
        }
        puts("");
        if (!options) {
            puts("No affordable legal building. Passing this action.");
            wait_key();
            return 0;
        }
        puts("Please select a card to build, or press '0' to skip.");
        int choice = choose_number(0, p->hand.size);
        if (choice <= 0) return 0;
        int id = card_at(&p->hand, choice - 1);
        describe_card(id);
        if (cheapest_site(p, id, bonus) == INT32_MAX) {
            puts(id >= TOWER && p->ability[id] ? "That city building already exists."
                                               : "Too expensive after available discounts.");
            wait_key();
            continue;
        }
        *plan = (BuildPlan){.building = id, .replacement = -1};
        if (p->ability[CRANE]) {
            printf("Sites and prices:");
            for (int j = -1; j < p->built; j++) if (can_afford(p, id, bonus, j)) {
                char key[12];
                short_key(j + 1, key);
                printf(" (%s)%s=%d", key, j < 0 ? "New" : card_names[p->buildings[j]],
                       building_cost(p, id, bonus, j));
            }
            puts("\nCrane: choose a site (0 = new). Replacing loses that building and stock.");
            int site = choose_number(0, p->built);
            if (site < 0) return 0;
            if (!can_afford(p, id, bonus, site - 1)) {
                puts("Not a legal or affordable site. Try another choice.");
                wait_key();
                continue;
            }
            plan->replacement = site - 1;
        }
        int due = building_cost(p, id, bonus, plan->replacement);
        char prompt[128];
        snprintf(prompt, sizeof(prompt), "Cost after discounts: %d. Build %s? [y] yes  [n] back",
                 due, card_names[id]);
        if (!ui_confirm(prompt)) continue;
        if (choose_payment(p, due, plan)) return 1;
    }
    return 0;
}
