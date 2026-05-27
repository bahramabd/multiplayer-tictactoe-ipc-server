#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game_structs.h"
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <time.h>
#include "print_output.h"
#include <sys/wait.h>
#include <stdbool.h>


#define PIPE(fd) socketpair(AF_UNIX, SOCK_STREAM, PF_UNIX, fd)


typedef struct {
    char character;
    char **a;
    int ac;
    int pid;
    int pipe[2]; 
} Player;

char **board= NULL;
gu *update= NULL;
int filled_count=0;


int grid_width,grid_height,streak_size, player_count;
Player players[FD_SETSIZE] ;

void parse(FILE *input) {
    fscanf(input, "%d %d %d %d", &grid_width,&grid_height,&streak_size, &player_count);

    board=malloc(grid_height* sizeof(char *));
    for (int i=0; i<grid_height; i++) {
    board[i] =calloc(grid_width,sizeof(char)); }
    update =malloc(grid_width *grid_height* sizeof(gu));


    
    for (int i = 0; i<player_count;i++) {
        fscanf(input, " %c %d", &players[i].character, &players[i].ac);
    players[i].a = malloc((players[i].ac+2) * sizeof(char *));
        
    char b[FD_SETSIZE];
        for (int j= 0; j< players[i].ac + 1; j++) {
            fscanf(input, "%s", b);
            players[i].a[j] = strdup(b); }
        players[i].a[players[i].ac + 1]=NULL;
    }
}




void process1() {
    for (int i= 0;i<player_count; i++){
      
        if (PIPE(players[i].pipe) == -1){
            perror("error");
            exit(1);
        }

     int pid = fork();
        if (pid == -1) {
            perror("error");
            exit(1);
        }
       if (pid == 0){
             close(players[i].pipe[0]); 
             dup2(players[i].pipe[1],0 ); 
             dup2(players[i].pipe[1],1 ) ; 
             close(players[i].pipe[1]); 
             execv(players[i].a[0],players[i].a) ;
             perror("errorr"); 
             exit(1);
        } else{
            
             players[i].pid = pid;
            close(players[i].pipe[1]); 
        }
        
    }
}








int check_bounds(cm msg) {
    if (msg.position.x<0) return 0;
    if (msg.position.x>=grid_width) return 0 ;
    if (msg.position.y< 0)  return 0 ;
     if (msg.position.y>= grid_height)  return  0 ;

    return 1; 
}

int is_empty(cm msg) {
    return board[msg.position.y][msg.position.x]=='\0'; 
}

void start(int fd, Player  *player) {
    sm response = {RESULT,0,filled_count};
    smp server_msg_log = {player->pid,&response};

    write(fd,&response, sizeof(sm));
    write(fd, update,sizeof(gu)*filled_count);
    print_output(NULL, &server_msg_log,update,filled_count);
}

bool is_winner(cm msg, char ch) {
    int dirs[4][2];

dirs[0][0] = 1;  
dirs[0][1] = 0;  dirs[1][0] = 0;  dirs[1][1] = 1;  
dirs[2][0] = 1;  dirs[2][1] = 1;  
dirs[3][0] = 1;  dirs[3][1] = -1; 
    for(int i= 0; i <4; i++) {
        int count = 1;
        for (int s= 1; s < streak_size; s++) {
              int nx= msg.position.x+ dirs[i][0]*s;
            int ny=msg.position.y+ dirs[i][1]*s;
            if (nx <0 || ny < 0 || nx >= grid_width || ny >= grid_height)break;
             if (board[ny][nx] == ch) count++ ;
            else break;
        }
        for(int s=1;s< streak_size; s++) {
            int nx=msg.position.x -dirs[i][0]*s;
            int ny=msg.position.y- dirs[i][1] *s;
            if (nx <0 || ny <0 || nx >= grid_width || ny>= grid_height) break;
            if (board[ny][nx] ==ch) count++;
            else break;
        }
        if(count>= streak_size)return true;
    }
    return false;
}

void mark(int fd, char c, Player *p, cm msg, int *game_over, char *winner) {
    sm response;
    int yes= check_bounds(msg) && is_empty(msg);

    if(yes){
        
        board[msg.position.y][msg.position.x] = c ;
         update[filled_count]= (gu){ msg.position,c } ;
        filled_count++;

        
        if(is_winner(msg,c)) {
            *game_over= 1 ;
            *winner= c;
        } else if (filled_count == grid_width * grid_height) {
            *game_over=5; 
        }
    }

    response.type= RESULT;
    response.success =yes ? 1 : 0 ;
    response.filled_count= filled_count;

     smp server_msg_log= {p->pid,&response} ;

     write(fd, &response, sizeof(sm));
    write(fd, update, sizeof(gu)*filled_count) ;
    print_output(NULL, &server_msg_log, update, filled_count);
}

void game() {
    int game_over=0;
    char winner ='\0';

    while (!game_over){
        fd_set read_fds;
        FD_ZERO(&read_fds);

         int max_fd= -5 ;
        for (int i = 0; i < player_count; i++){
            FD_SET(players[i].pipe[0], &read_fds);
            if (players[i].pipe[0]>max_fd)
                max_fd = players[i].pipe[0];}

        struct timeval timeout={0,1000} ;  
        int a= select(max_fd+1, &read_fds, NULL, NULL, &timeout);

          if (a<0) break;

        for (int i= 0; i<player_count;i++){
            int fd= players[i].pipe[0] ;
                if(FD_ISSET(fd, &read_fds)) {
                cm msg ;
                long b = read(fd, &msg, sizeof(cm));
                if(b <= 0)continue;
                cmp client_msg_log = {players[i].pid,&msg};
                print_output(&client_msg_log, NULL, NULL, 0);

                if(msg.type == START) {
                    start(fd, &players[i]) ;
                } else if(msg.type == MARK) {
                    mark(fd, players[i].character, &players[i], msg, &game_over, &winner);
                }
            }
         }}

    sm endmsg= {END,0,0};
    for(int i= 0; i< player_count;i++){
        write(players[i].pipe[0], &endmsg, sizeof(sm));
        smp endd = { players[i].pid,&endmsg } ;
        print_output(NULL, &endd, NULL, 0) ; 
       }

    if(game_over==1)
        printf("Winner: Player%c\n", winner);
        else
           printf("Draw\n");
}


  void reaping() {
    for(int i=0;i<player_count; i++){
        int s ;
          waitpid(players[i].pid,&s,0) ;
    }
}
void closing() {
    for (int i= 0;i< player_count;i++){
        close(players[i].pipe[0]);    }}
  void free_all() {
    for (int i = 0;   i < player_count; i++){
        for(int j= 0; j<= players[i].ac; j++){
            free(players[i].a[j]) ; 
        }
        free(players[i].a);

    }
    for (int i = 0; i< grid_height;i++){
    free(board[i]) ;
}free(board);}
void print_board() {
    for (int y = 0;y <grid_height; y++){
        for (int x =0;x<grid_width; x++){
            char c = board[y][x];
            if(c)
            printf("%c ",c);  }
        printf("\n");
    }
    printf("\n");
}


int main() {
    parse(stdin);
    process1();
    game();
  //  print_board1();
    reaping();
    closing();
    free_all();
    return 0;
}
