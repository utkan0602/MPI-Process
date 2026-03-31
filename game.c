#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "mpi.h"

#define MOD_P2P 0
#define MOD_COLLECTIVE 1

// Move representations
const char *moves[] = {"ROCK", "PAPER", "SCISSORS"};

int main(int argc, char *argv[])
{
    MPI_Init(&argc, &argv);

    const int MAX_SCORE = 100;
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    int game_mode = -1;
    srand(time(NULL) + rank); // Seed random number generator with unique value per process

    // Only rank 0 prompts and reads user input
    // Select the game mode. 
    if (rank == 0)
    {
        printf("Select mode: 0 (P2P) or 1 (Collective): ");
        fflush(stdout);
        scanf("%d", &game_mode);
        fflush(stdin);
    }

    // Synchronize all processes before broadcasting
    MPI_Barrier(MPI_COMM_WORLD);

    // Broadcast game_mode from rank 0 to all other processes
    MPI_Bcast(&game_mode, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Now all processes know the game mode and print their rank
    if (game_mode == MOD_P2P){
    // 0 : Rock, 1 : Paper, 2 : Scissors
       int round_number = 0;
       int process0_score = 0;
       int process1_score = 0;
       int process0_move, process1_move;
         while (process0_score < MAX_SCORE && process1_score < MAX_SCORE && round_number < 1000) // Limit rounds to prevent infinite loop
         {
            
            if(rank == 0){
                printf("==========================\n");
                int process1_move_received;
                process0_move = rand() % 3;
                MPI_Recv(&process1_move_received, 1, MPI_INT, 1, round_number, MPI_COMM_WORLD, MPI_STATUS_IGNORE); // Receive player 1's move from player 1
                // printf("Round %d: (Player 0) move: %d, (Player 1) move: %d\n", round_number, process0_move, process1_move_received);
                
                // Determine the winner of the round and update scores
                if (process0_move == process1_move_received) {
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s,****** It's a tie! ****** Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move_received], process0_score, process1_score);
                } else if ((process0_move == 0 && process1_move_received == 2) || 
                           (process0_move == 1 && process1_move_received == 0) || 
                           (process0_move == 2 && process1_move_received == 1)) {
                    printf("*** PLAYER 0 WIN THE ROUND ***\n");
                    process0_score++; // Player 0 wins the round
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s, Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move_received], process0_score, process1_score);
                } else {
                    printf("*** PLAYER 1 WIN THE ROUND ***\n");
                    process1_score++; // Player 1 wins the round
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s, Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move_received], process0_score, process1_score);                    
                }
            } else if (rank == 1){
                process1_move = rand() % 3; // Simulate player 1's move (0, 1, or 2)
                MPI_Send(&process1_move, 1, MPI_INT, 0, round_number, MPI_COMM_WORLD); // Send player 1's move to player 0
            }
             round_number++;       
     
            }
    }
    else if (game_mode == MOD_COLLECTIVE)
    {
        // Implement collective game logic here, e.g., using MPI_Reduce to determine the winner based on all players' moves
        int round_number = 0;
        int process0_score = 0;
        int process1_score = 0;
        int all_moves[2]; // Array to hold moves from all processes
        
        while (process0_score < MAX_SCORE && process1_score < MAX_SCORE && round_number < 1000)
        {
            int my_move = rand() % 3; // Each process generates its move
            
            // Gather all moves to process 0
            MPI_Gather(&my_move, 1, MPI_INT, all_moves, 1, MPI_INT, 0, MPI_COMM_WORLD);
            
            // Only process 0 acts as referee
            if(rank == 0)
            {
                printf("==========================\n");
                int process0_move = all_moves[0];
                int process1_move = all_moves[1];
                
                // Determine the winner of the round and update scores
                if (process0_move == process1_move) {
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s,****** It's a tie! ****** Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move], process0_score, process1_score);
                } else if ((process0_move == 0 && process1_move == 2) || 
                           (process0_move == 1 && process1_move == 0) || 
                           (process0_move == 2 && process1_move == 1)) {
                    printf("*** PLAYER 0 WIN THE ROUND ***\n");
                    process0_score++; // Player 0 wins the round
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s, Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move], process0_score, process1_score);
                } else {
                    printf("*** PLAYER 1 WIN THE ROUND ***\n");
                    process1_score++; // Player 1 wins the round
                    printf("Round %d: (Player 0) move: %s, (Player 1) move: %s, Scores => [Player 0]: %d, [Player 1]: %d\n", round_number, moves[process0_move], moves[process1_move], process0_score, process1_score);
                }
            }
            
            // Broadcast scores to all processes
            MPI_Bcast(&process0_score, 1, MPI_INT, 0, MPI_COMM_WORLD);
            MPI_Bcast(&process1_score, 1, MPI_INT, 0, MPI_COMM_WORLD);
            
            // Synchronize all processes before next round
            MPI_Barrier(MPI_COMM_WORLD);
            
            round_number++;
        }
        
        if(rank == 0)
        {
            printf("\n========== FINAL RESULTS ==========\n");
            if (process0_score == MAX_SCORE)
            {
                printf("Player 0 wins the game!\n");
            }
            else
            {
                printf("Player 1 wins the game!\n");
            }
            printf("Final Scores => [Player 0]: %d, [Player 1]: %d\n", process0_score, process1_score);
        }
    }
    else
    {
        printf("Invalid game mode selected.\n");
    }


    MPI_Finalize();
    return 0;
}