#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "mpi.h"

#define P2P_MODE 0
#define COLLECTIVE_MODE 1
#define MAX_SCORE 5
#define NUM_MOVES 3

enum Move { ROCK = 0, PAPER = 1, SCISSORS = 2 };
const char *move_names[] = {"ROCK", "PAPER", "SCISSORS"};

int determine_winner(int move0, int move1)
{
    if (move0 == move1) return 0;
    if ((move0 == ROCK && move1 == SCISSORS) ||
        (move0 == PAPER && move1 == ROCK) ||
        (move0 == SCISSORS && move1 == PAPER))
        return 1;
    return -1;
}

int main(int argc, char *argv[])
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0)
            printf("Error: This program must be run with exactly 2 processes.\n");
        MPI_Finalize();
        return 1;
    }

    srand((unsigned int)(time(NULL) + rank * 100));

    int mode = -1;

    if (rank == 0) {
        printf("## The game starts\n");
        printf("Select mode: 0 (P2P) or 1 (Collective)\n");
        fflush(stdout);

        if (scanf("%d", &mode) != 1 || (mode != P2P_MODE && mode != COLLECTIVE_MODE)) {
            printf("Invalid mode selected.\n");
            mode = -1;
        }
    }

    MPI_Bcast(&mode, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (mode != P2P_MODE && mode != COLLECTIVE_MODE) {
        MPI_Finalize();
        return 0;
    }

    if (rank == 0) {
        printf("Mode: %d\n", mode);
    }

    int score0 = 0, score1 = 0;
    int turn = 1;

    while (score0 < MAX_SCORE && score1 < MAX_SCORE) {
        int move0 = -1, move1 = -1;

        if (mode == P2P_MODE) {
            if (rank == 0) {
                move0 = rand() % NUM_MOVES;
                MPI_Recv(&move1, 1, MPI_INT, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            } else {
                move1 = rand() % NUM_MOVES;
                MPI_Send(&move1, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
            }
        } else {
            int my_move = rand() % NUM_MOVES;
            int all_moves[2];
            MPI_Gather(&my_move, 1, MPI_INT, all_moves, 1, MPI_INT, 0, MPI_COMM_WORLD);

            if (rank == 0) {
                move0 = all_moves[0];
                move1 = all_moves[1];
            }
        }

        if (rank == 0) {
            int winner = determine_winner(move0, move1);

            printf("Turn %d, Process-0: %s, Process-1: %s\n",
                   turn, move_names[move0], move_names[move1]);

            if (winner == 0) {
                printf("Draw, replay the round.\n");
            } else if (winner == 1) {
                score0++;
                printf("Process-0 wins, Score: %d - %d\n", score0, score1);
                turn++;
            } else {
                score1++;
                printf("Process-1 wins, Score: %d - %d\n", score0, score1);
                turn++;
            }
        }

        MPI_Bcast(&score0, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&score1, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&turn, 1, MPI_INT, 0, MPI_COMM_WORLD);
    }

    if (rank == 0) {
        printf("Process-%d has won the game with score: %d - %d in %d turns.\n",
               (score0 == MAX_SCORE ? 0 : 1), score0, score1, turn - 1);
        printf("## The game ends\n");
    }

    MPI_Finalize();
    return 0;
}
