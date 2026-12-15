#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include<stdio.h>
#include<stdint.h>
#include<stdlib.h>
#include<time.h>
#include<string.h>
#include<termios.h>

#include <unistd.h>
#include "rules.h"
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

void setting(game_setting *set)
{
	char *pError_mes = NULL;
	while(1){
		clear_screen();
		int opt = 0;
	
		if(set -> difficulty == 0){
			printf("Difficulty: Normal\nNumbers of the players: %u\n", set->players);
		}
		else if(set -> difficulty == 1){
			printf("Difficulty: Easy\nNumbers of the players: %u\n", set->players);
		}
		else{
			printf("Difficulty: Practice\nNumbers of the players: %u\n", set->players);
		}
		
		puts("---------------------");
		puts("1. Change difficulty");
		puts("2. Increase players");
		puts("3. Decrease players");
		puts("0. Back");
		if(pError_mes){
			puts("---------------------");
			printf("%s\n", pError_mes);
		}
		
		opt = getch();
		if (feof(stdin) || ferror(stdin)) return;
		if(opt == '1'){
			set -> difficulty++;
			if(set -> difficulty > 2){
				set -> difficulty = 0;
			}
			pError_mes = NULL;
		}
		else if(opt == '2'){
			if(set -> players < 4){
				set->players++;
				pError_mes = NULL;
			}	
			else{
				pError_mes = "The maximum of the players is 4";
			}
				
		}
		else if(opt == '3'){			
			if(set -> players > 2){
				set->players--;
				pError_mes = NULL;
			}
			else{
				pError_mes = "The minimum number of players is 2";
			}
		
		}
		else if(opt == '0'){			
			return;
		}
		else{
			continue;
		}
	}
}

void intro(void)
{
	clear_screen();
	puts("Hello there!");
	puts("Here are some guidelines for you.");
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("Following is an example of gaming interface.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("The first line tell you who is the governor and numbers of the supply and the discard.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("Next, it tells you which roles are able to be selected.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("Then, there is the building area, so you could know the buildings have been built.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("And let's lood at hand.");
	puts("It shows the cards you own now and the cost of each card in the middle of the curly brackets.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the interface:");
	puts("Last but not least, there is the system information helps you to realize what to do at the bottom.");
	puts("");
	ex();
	wait_key();
	
	clear_screen();
	puts("About the game play:");
	puts("When it informs you to select something, you need to press the corresponding key according to the information on the interface.");
	puts("");
	puts("e.g. It tells you \"You need to discard down to 4 cards.\"");
	puts("And cards in your hand are (1)[City hall{6}]   (2)[Gold mine{1}]   (3)[Carpenter{3}]   (4)[Coffee roaster{4}]   (5)[Sugar mill{2}]");
	puts("If you want to discard sugar mill, you need to press the '5' button on your keyboard.");
	puts("From time to time, you also need to confirm your actions by pressing 'y' on your keyboard.");
	puts("");
	puts("Pressing any other key means you would like to cancel.");
	puts("");
	puts("By the way, you have chances to end the game right away and retutn to main menu by pressing Esc while the end of a round.");
	wait_key();
	
	clear_screen();
	puts("About the rules:");
	puts("Choose a role, then let every player resolve its action in order.");
	puts("Build by paying with other cards. Produce goods and trade them for cards.");
	puts("The game ends after a Builder phase in which anyone reaches 12 buildings.");
	puts("Highest victory points win. Ties use cards in hand plus stored goods.");
	wait_key();
	
	clear_screen();
	puts("Anyway, hope you enjoy this game ^^");
	wait_key();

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

void wait_key(void)
{
    puts("Press any key to continue...");
    getch();
}

int choose_number(int min, int max)
{
    for (;;) {
        int key = getch();
        if (key == EOF) return -1;
        int choice;
        if (key >= '0' && key <= '9') choice = key - '0';
        else if (key >= 'a' && key <= 'z') choice = key - 'a' + 10;
        else continue;
        if (choice >= min && choice <= max) return choice;
    }
}

void end_game(Table *table)
{
    if (!table->settings.demo) clear_screen();
    unsigned winners = winner_mask(table);
    printf("Game over after %d rounds.\n", table->round);
    for (int i = 0; i < table->settings.players; i++) {
        Player *p = &table->player[i];
        unsigned score = count_points(p->buildings, p->ability, p->chapel);
        printf("Player %d: buildings=%d points=%u hand=%d goods=%d\n",
               i + 1, p->built, score, p->hand.size, goods_count(p));
    }
    printf("Winner(s):");
    for (int i = 0; i < table->settings.players; i++)
        if (winners & (1u << i)) printf(" %d", i + 1);
    puts("");
    if (!table->settings.demo) {
        puts(winners & 1u ? "You are a winner!" : "You were player 1.");
        wait_key();
    }
}

uint32_t count_points(const int32_t *construction, const int8_t *ability, int32_t chapel)
{
	uint32_t counter = 0;
	for(int i = 0; i < 12 && construction[i] != -1; i++){
		counter += points[construction[i]];
	}
	counter += chapel;
	
	if(ability[TRIUMPHAL_ARCH]){
		uint8_t kind = 0;
		if(ability[STATUE]){
			kind++;
		}
		if(ability[VICTORY_COLUMN]){
			kind++;
		}
		if(ability[HERO]){
			kind++;
		}
		
		switch(kind){
			case 1:
				counter += 4;
			break;
			case 2:
				counter += 6;
			break;
			case 3:
				counter += 8;
			break;
			default:
			
			break;
		}
		
	}
	
	if(ability[GUILD_HALL]){
		for(int i = 0; i < 12 && construction[i] != -1; i++){
			if(construction[i] <= SILVER_SMELTER){
				counter += 2;
			}
		}
	}
	
	if(ability[CITY_HALL]){
		for(int i = 0; i < 12 && construction[i] != -1; i++){
			if(construction[i] >= TOWER){
				counter++;
			}
		}
	}
	
	if(ability[PALACE]){
		counter += counter / 4;
	}
	
	return counter;
}

void print_building(int32_t **construction, int32_t **good, uint8_t pNum, int32_t chapel[])
{

	for(int i = 0; i < pNum; i++){
		if(i == 0){
			puts("Your buildings: ");
		}
		else{
			printf("CPU %d's buildings: \n",i);
		}
		
		for(int j = 0; j < 12 && construction[i][j] != -1; j++){
			if(j + 1 <= 9){
				printf("(%d)", j + 1);
			}
			else{
				printf("(%c)", j - 9 + 'a');
			}
			switch(construction[i][j]){
				case INDIGO_PLANT: //0
					if(good[i][j] >= 0){
						printf("\033[34m%s[good]   \033[0m",pa);
					}
					else{
						printf("\033[34m%s   \033[0m",pa);
					}
				break;
				case SUGAR_MILL: //1
					if(good[i][j] >= 0){
						printf("\033[37m%s[good]   \033[0m",pb);
					}
					else{
						printf("\033[37m%s   \033[0m",pb);
					}
				break;
				case TOBACCO_STORAGE: //2
					if(good[i][j] >= 0){
						printf("\033[33m%s[good]   \033[0m",pc);
					}
					else{
						printf("\033[33m%s   \033[0m",pc);
					}
				break;
				case COFFEE_ROASTER: //3
					if(good[i][j] >= 0){
						printf("\033[31m%s[good]   \033[0m",pd);
					}
					else{
						printf("\033[31m%s   \033[0m",pd);
					}
				break;
				case SILVER_SMELTER: //4
					if(good[i][j] >= 0){
						printf("\033[36m%s[good]   \033[0m",pe);
					}
					else{
						printf("\033[36m%s   \033[0m",pe);
					}
				break;
				case TOWER: //5
					printf("\033[35m%s   \033[0m",sa);
				break;
				case CHAPEL: //6
					printf("\033[35m%s[%d]   \033[0m",sb,chapel[i]);
				break;
				case SMITHY: //7
					printf("\033[35m%s   \033[0m",sc);
				break;
				case POOR_HOUSE: //8
					printf("\033[35m%s   \033[0m",sd);
				break;
				case BLACK_MARKET: //9
					printf("\033[35m%s   \033[0m",se);
				break;
				case CRANE: //10
					printf("\033[35m%s   \033[0m",sf);
				break;
				case CARPENTER: //11
					printf("\033[35m%s   \033[0m",sg);
				break;
				case QUARRY: //12
					printf("\033[35m%s   \033[0m",sh);
				break;
				case WELL: //13
					printf("\033[35m%s   \033[0m",si);
				break;
				case AQUEDUCT: //14
					printf("\033[35m%s   \033[0m",sj);
				break;
				case MARKET_STAND: //15
					printf("\033[35m%s   \033[0m",sk);
				break;
				case MARKET_HALL: //16
					printf("\033[35m%s   \033[0m",sl);
				break;
				case TRADING_POST: //17
					printf("\033[35m%s   \033[0m",sm);
				break;
				case ARCHIVE: //18
					printf("\033[35m%s   \033[0m",sn);
				break;
				case PREFECTURE: //19
					printf("\033[35m%s   \033[0m",so);
				break;
				case GOLD_MINE: //20
					printf("\033[35m%s   \033[0m",sp);
				break;
				case LIBRARY: //21
					printf("\033[35m%s   \033[0m",sq);
				break;
				case STATUE: //22
					printf("\033[35m%s   \033[0m",sr);
				break;
				case VICTORY_COLUMN: //23
					printf("\033[35m%s   \033[0m",ss);
				break;
				case HERO: //24
					printf("\033[35m%s   \033[0m",st);
				break;
				case GUILD_HALL: //25
					printf("\033[35m%s   \033[0m",su);
				break;
				case CITY_HALL: //26
					printf("\033[35m%s   \033[0m",sv);
				break;
				case TRIUMPHAL_ARCH: //27
					printf("\033[35m%s   \033[0m",sw);
				break;
				case PALACE: //28
					printf("\033[35m%s   \033[0m",sx);
				break;
			}
			if((j + 1) % 4 == 0){
				puts("");
			}
		}
		puts("");
		puts("------------------------------------------------------------------------");
	}
	printf("\033[0m");
	return;
}

void print_hand(sList *hand, const uint8_t *cost)
{
	sListNode *pNode = hand -> pHead;
	uint8_t counter = 1;
	while(pNode){
		if(counter <= 9){
				printf("(%hhu)", counter);
			}
			else{
				printf("(%c)", counter - 10 + 'a');
			}
		switch(pNode -> data){
			case INDIGO_PLANT: //0
				printf("\033[34m[%s{%hhu}]   \033[0m", pa, cost[INDIGO_PLANT]);
			break;
			case SUGAR_MILL: //1
				printf("\033[37m[%s{%hhu}]   \033[0m", pb, cost[SUGAR_MILL]);
			break;
			case TOBACCO_STORAGE: //2
				printf("\033[33m[%s{%hhu}]   \033[0m", pc, cost[TOBACCO_STORAGE]);
			break;
			case COFFEE_ROASTER: //3
				printf("\033[31m[%s{%hhu}]   \033[0m", pd, cost[COFFEE_ROASTER]);
			break;
			case SILVER_SMELTER: //4
				printf("\033[36m[%s{%hhu}]   \033[0m", pe, cost[SILVER_SMELTER]);
			break;
			case TOWER: //5
				printf("\033[35m[%s{%hhu}]   \033[0m", sa, cost[TOWER]);
			break;
			case CHAPEL: //6
				printf("\033[35m[%s{%hhu}]   \033[0m", sb, cost[CHAPEL]);
			break;
			case SMITHY: //7
				printf("\033[35m[%s{%hhu}]   \033[0m", sc, cost[SMITHY]);
			break;
			case POOR_HOUSE: //8
				printf("\033[35m[%s{%hhu}]   \033[0m", sd, cost[POOR_HOUSE]);
			break;
			case BLACK_MARKET: //9
				printf("\033[35m[%s{%hhu}]   \033[0m", se, cost[BLACK_MARKET]);
			break;
			case CRANE: //10
				printf("\033[35m[%s{%hhu}]   \033[0m", sf, cost[CRANE]);
			break;
			case CARPENTER: //11
				printf("\033[35m[%s{%hhu}]   \033[0m", sg, cost[CARPENTER]);
			break;
			case QUARRY: //12
				printf("\033[35m[%s{%hhu}]   \033[0m", sh, cost[QUARRY]);
			break;
			case WELL: //13
				printf("\033[35m[%s{%hhu}]   \033[0m", si, cost[WELL]);
			break;
			case AQUEDUCT: //14
				printf("\033[35m[%s{%hhu}]   \033[0m", sj, cost[AQUEDUCT]);
			break;
			case MARKET_STAND: //15
				printf("\033[35m[%s{%hhu}]   \033[0m", sk, cost[MARKET_STAND]);
			break;
			case MARKET_HALL: //16
				printf("\033[35m[%s{%hhu}]   \033[0m", sl, cost[MARKET_HALL]);
			break;
			case TRADING_POST: //17
				printf("\033[35m[%s{%hhu}]   \033[0m", sm, cost[TRADING_POST]);
			break;
			case ARCHIVE: //18
				printf("\033[35m[%s{%hhu}]   \033[0m", sn, cost[ARCHIVE]);
			break;
			case PREFECTURE: //19
				printf("\033[35m[%s{%hhu}]   \033[0m", so, cost[PREFECTURE]);
			break;
			case GOLD_MINE: //20
				printf("\033[35m[%s{%hhu}]   \033[0m", sp, cost[GOLD_MINE]);
			break;
			case LIBRARY: //21
				printf("\033[35m[%s{%hhu}]   \033[0m", sq, cost[LIBRARY]);
			break;
			case STATUE: //22
				printf("\033[35m[%s{%hhu}]   \033[0m", sr, cost[STATUE]);
			break;
			case VICTORY_COLUMN: //23
				printf("\033[35m[%s{%hhu}]   \033[0m", ss, cost[VICTORY_COLUMN]);
			break;
			case HERO: //24
				printf("\033[35m[%s{%hhu}]   \033[0m", st, cost[HERO]);
			break;
			case GUILD_HALL: //25
				printf("\033[35m[%s{%hhu}]   \033[0m", su, cost[GUILD_HALL]);
			break;
			case CITY_HALL: //26
				printf("\033[35m[%s{%hhu}]   \033[0m", sv, cost[CITY_HALL]);
			break;
			case TRIUMPHAL_ARCH: //27
				printf("\033[35m[%s{%hhu}]   \033[0m", sw, cost[TRIUMPHAL_ARCH]);
			break;
			case PALACE: //28
				printf("\033[35m[%s{%hhu}]   \033[0m", sx, cost[PALACE]);
			break;
		}
		counter++;
		pNode = pNode -> pNext;
	}
	puts("");
	
	return;
}

void show_table(Table *table)
{
    if (table->settings.demo) return;
    const char *names[] = {"Builder", "Councillor", "Producer", "Prospector", "Trader"};
    int32_t *construction[MAX_PLAYERS], *goods[MAX_PLAYERS], chapel[MAX_PLAYERS];
    for (int i = 0; i < table->settings.players; i++) {
        construction[i] = table->player[i].buildings;
        goods[i] = table->player[i].goods;
        chapel[i] = table->player[i].chapel;
    }
    clear_screen();
    printf("Round %d | Governor: Player %d | Supply: %d | Discard: %d\n",
           table->round, table->governor + 1, table->supply.size - table->supply.next,
           table->supply.discard.size);
    puts("Available roles:");
    for (int i = 0; i < 5; i++) {
        if (table->available[i]) printf("(%d)%s   ", i + 1, names[i]);
    }
    puts("");
    print_building(construction, goods, table->settings.players, chapel);
    puts("Hand:");
    print_hand(&table->player[0].hand, cost);
}

static void describe_card(int id)
{
    switch(id){
		case INDIGO_PLANT: //0
			puts(ipa);
		break;
		case SUGAR_MILL: //1
			puts(ipb);
		break;
		case TOBACCO_STORAGE: //2
			puts(ipc);
		break;
		case COFFEE_ROASTER: //3
			puts(ipd);
		break;
		case SILVER_SMELTER: //4
			puts(ipe);
		break;
		case TOWER: //5
			puts(isa);
		break;
		case CHAPEL: //6
			puts(isb);
		break;
		case SMITHY: //7
			puts(isc);
		break;
		case POOR_HOUSE: //8
			puts(isd);
		break;
		case BLACK_MARKET: //9
			puts(ise);
		break;
		case CRANE: //10
			puts(isf);
		break;
		case CARPENTER: //11
			puts(isg);
		break;
		case QUARRY: //12
			puts(ish);
		break;
		case WELL: //13
			puts(isi);
		break;
		case AQUEDUCT: //14
			puts(isj);
		break;
		case MARKET_STAND: //15
			puts(isk);
		break;
		case MARKET_HALL: //16
			puts(isl);
		break;
		case TRADING_POST: //17
			puts(ism);
		break;
		case ARCHIVE: //18
			puts(isn);
		break;
		case PREFECTURE: //19
			puts(iso);
		break;
		case GOLD_MINE: //20
			puts(isp);
		break;
		case LIBRARY: //21
			puts(isq);
		break;
		case STATUE: //22
			puts(isr);
		break;
		case VICTORY_COLUMN: //23
			puts(iss);
		break;
		case HERO: //24
			puts(ist);
		break;
		case GUILD_HALL: //25
			puts(isu);
		break;
		case CITY_HALL: //26
			puts(isv);
		break;
		case TRIUMPHAL_ARCH: //27
			puts(isw);
		break;
		case PALACE: //28
			puts(isx);
		break;
	}
    if (points[id]) printf("Victory points: %u\n", (unsigned)points[id]);
    else puts("Victory points depend on your final buildings.");
}

// Select payments on a preview hand. Cancelling here leaves all real cards,
// goods and abilities untouched, including partially selected payments.
static int choose_payment(const Player *p, int due, BuildPlan *plan)
{
    if (p->ability[BLACK_MARKET] && goods_count(p) && due) {
        int limit = goods_count(p);
        if (limit > 2) limit = 2;
        while (plan->goods_used < limit && due > 0) {
            puts("Black market: select a building with goods, or 0 to finish.");
            int choice = choose_number(0, p->built);
            if (choice < 0) return 0;
            if (choice == 0) break;
            int index = choice - 1;
            if (p->goods[index] == -1 || (plan->goods_used && plan->goods[0] == index)) {
                puts("Select an unused good.");
                continue;
            }
            plan->goods[plan->goods_used++] = index;
            due--;
        }
    }
    if (due > p->hand.size - 1) {
        puts("You do not have enough cards to pay.");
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

int choose_human_build(Table *table, int bonus, BuildPlan *plan)
{
    const Player *p = &table->player[0];
    while (p->hand.size && !feof(stdin) && !ferror(stdin)) {
        show_table(table);
        puts("Please select a card to build, or press '0' to skip.");
        int choice = choose_number(0, p->hand.size);
        if (choice <= 0) return 0;
        int id = card_at(&p->hand, choice - 1);
        describe_card(id);
        int due = building_cost(p, id, bonus, -1);
        if (due < 0) {
            puts("You cannot build another copy of this special building.");
            wait_key();
            continue;
        }
        printf("Cost after discounts: %d. Build this card? Press 'y' for yes.\n", due);
        if (getch() != 'y') continue;
        *plan = (BuildPlan){.building = id, .replacement = -1};
        if (p->ability[CRANE]) {
            puts("Crane: replace a building and lose its effect and goods, or 0 for a new site.");
            choice = choose_number(0, p->built);
            if (choice < 0) return 0;
            plan->replacement = choice - 1;
            due = building_cost(p, id, bonus, plan->replacement);
        }
        if (choose_payment(p, due, plan)) return 1;
    }
    return 0;
}
