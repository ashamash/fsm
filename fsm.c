#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TRANSITIONS 100
#define ERROR_SYNTAX_ERROR 1
#define ERROR_FILE_ERROR 2
#define ERROR_DUPLICATE_ENTRY 3
#define ERROR_AMBIGUOUS_ENTRY 4
#define ERROR_NEXT_STATE_NOT_FOUND 5
#define ERROR_TOO_MANY_TRANSITIONS 6

#define TRUE 1
#define FALSE 0

int debugger_enabled = FALSE;

#define DEBUGGER_COMMAND_PRINT 'p'
#define DEBUGGER_COMMAND_NEXT 'n'
#define DEBUGGER_PROMPT "FSM debugger> "

struct transitions {
  int current_state;
  char input;
  int next_state;
};

int num_transitions = 0;
struct transitions fsm_transitions[MAX_TRANSITIONS];

char *error_string(int error_code)
{
  switch (error_code) {
  case ERROR_SYNTAX_ERROR:
    return "syntax error in input";
  case ERROR_FILE_ERROR:
    return "input file could not be opened";
  case ERROR_DUPLICATE_ENTRY:
    return "duplicate entry";
  case ERROR_AMBIGUOUS_ENTRY:
    return "ambiguous entry";
  case ERROR_NEXT_STATE_NOT_FOUND:
    return "next state not found";
  case ERROR_TOO_MANY_TRANSITIONS:
    return "too many transitions (limit is 100)";
  }

  return "unknown error code";
}

int add_transition(int current_state, int input, int next_state)
{
  int i;

  for (i = 0; i < num_transitions; i++) {
    if ((fsm_transitions[i].current_state == current_state) &&
	(fsm_transitions[i].input == input)) {
      if (fsm_transitions[i].next_state == next_state) {
	return ERROR_DUPLICATE_ENTRY;
      }
      return ERROR_AMBIGUOUS_ENTRY;
    }
  }

  if (num_transitions >= MAX_TRANSITIONS) {
    return ERROR_TOO_MANY_TRANSITIONS;
  }

  /* if we made it this far, then this is input is valid, add it to the state machine */
  fsm_transitions[num_transitions].current_state = current_state;
  fsm_transitions[num_transitions].input = input;
  fsm_transitions[num_transitions].next_state = next_state;
  num_transitions++;

  return 0;
}

int find_transition(int current_state, char input) {
  int i;

  for(i = 0; i < num_transitions; i++) {
    if ((fsm_transitions[i].current_state == current_state) &&
	(fsm_transitions[i].input == input)) {
      return fsm_transitions[i].next_state;
    }
  }

  return -1;
}

int is_valid_input(char input) 
{
  return ((input >= 'a') && (input <= 'z'));
}

void print_fsm(int current_state, int next_state) 
{
  int i;
  printf("The FSM is currently in state %d\n", current_state);
  printf("FSM has %d transitions\n", num_transitions);
  for(i = 0; i < num_transitions; i++) {
    printf("transition %d: state %d with input %c goes to state %d\n",
	   i, 
	   fsm_transitions[i].current_state, 
	   fsm_transitions[i].input, 
	   fsm_transitions[i].next_state);
  }
}

int read_states(char *states_filename) 
{
  int current_state, next_state;
  unsigned char input;
  int retval = 0;
  int lineno = 0;
  FILE *fp;

  printf("processing FSM definition file %s\n", states_filename);

  fp = fopen(states_filename, "r");
  if (fp == NULL) {
    perror(states_filename);
    return ERROR_FILE_ERROR;
  }

  while (1) {
    lineno++;
    retval = fscanf(fp, " %d:%c>%d", &current_state, &input, &next_state);
    if (retval == EOF) {
      /* end of file: an empty file is a valid FSM with no transitions */
      retval = 0;
      break;
    }
    if(retval != 3) {
      fprintf(stderr, "%s: invalid content at line number %d\n", states_filename, lineno);
      retval = ERROR_SYNTAX_ERROR;
      break;
    }

    if(!is_valid_input(input)) {
      fprintf(stderr, "%s: invalid input %c at line number %d\n", 
	      states_filename, input, lineno);
      retval = ERROR_SYNTAX_ERROR;
      break;
    }

    if((current_state < 0) || (next_state < 0)) {
      fprintf(stderr, "%s: negative state number at line number %d\n",
	      states_filename, lineno);
      retval = ERROR_SYNTAX_ERROR;
      break;
    }
      
    retval = add_transition(current_state, input, next_state);
    if(retval != 0) {
      fprintf(stderr, "%s: %s error at line %d\n", states_filename, error_string(retval), lineno);
      break;
    }
    // printf("  line %d: adding transition: from state=%d, input=%c, next state=%d\n", lineno, current_state, input, next_state);
  }
  fclose(fp);
  printf("FSM has %d transitions\n", num_transitions);
  return retval;
}

void debugger(int current_state, int next_state) 
{
  char command;

  if(debugger_enabled == FALSE) {
    return;
  }

  printf("%s", DEBUGGER_PROMPT);
  while (1) {
    command = fgetc(stdin);

    if (command == EOF) {
      debugger_enabled = FALSE;
      return;
    }

    if (command == '\n') {
      continue;
    }

    if(command == DEBUGGER_COMMAND_NEXT) {
      return;
    }

    if(command == DEBUGGER_COMMAND_PRINT) {
      print_fsm(current_state, next_state);
    } else {
      printf("invalid debugger command %c: valid inputs are %c and %c\n", 
	     command,
	     DEBUGGER_COMMAND_NEXT,
	     DEBUGGER_COMMAND_PRINT);
    }
    
    printf("%s", DEBUGGER_PROMPT);
  }
}

int read_and_process_inputs(char *inputs_filename)
{
  unsigned char input = 0;
  int lineno = 0;
  int stepno = 0;
  int retval = 0;
  int current_state = 0, next_state = 0;
  FILE *fp = NULL;

  printf("processing FSM inputs file %s\n", inputs_filename);

  fp = fopen(inputs_filename, "r");
  if (fp == NULL) {
    perror(inputs_filename);
    return ERROR_FILE_ERROR;
  }

  while (1) {
    lineno++;
    /* the leading space skips blank lines and whitespace between inputs */
    retval = fscanf(fp, " %c", &input);
    if (retval == EOF) {
      /* end of file: an empty inputs file is valid and runs zero steps */
      retval = 0;
      break;
    }
    next_state = find_transition(current_state, input);
    if(next_state < 0) {
      fprintf(stderr, "%s: invalid input %c at line number %d, no next state found\n",
	      inputs_filename, input, lineno);
      retval = ERROR_NEXT_STATE_NOT_FOUND;
      break;
    }

    debugger(current_state, next_state);

    printf("  at step %d, input %c transitions FSM from state %d to state %d\n", 
	   stepno, input, current_state, next_state);
    current_state = next_state;
    retval = 0;
    stepno++;
  }
  fclose(fp);
  if(retval == 0) {
    printf("after %d steps, state machine finished successfully at state %d\n", 
	   stepno, current_state);
  }
  return retval;
}

int main(int argc, char **argv)
{
  int retval;
  char *states_filename, *inputs_filename;

  if ((argc != 3) && (argc != 4)) {
    fprintf(stderr, "%s: [-d] fsm_states_filename fsm_inputs_filename\n", argv[0]);
    exit(1);
  }

  if (argc == 4) {
    if(strcmp(argv[1], "-d") == 0) {
      debugger_enabled = TRUE;
      states_filename=argv[2];
      inputs_filename=argv[3];
    } else {
      fprintf(stderr, "%s: [-d] fsm_states_filename fsm_inputs_filename\n", argv[0]);
      exit(1);
    }
  }

  if (argc == 3) {
    states_filename=argv[1];
    inputs_filename=argv[2];
  }
  
  retval = read_states(states_filename);
  if (retval != 0) {
    fprintf(stderr, "%s: invalid content in file, exiting\n", states_filename);
    exit(1);
  }

  /* process the inputs and run the state machine */
  retval = read_and_process_inputs(inputs_filename);
  if (retval != 0) {
    fprintf(stderr, "%s: invalid inputs in file, exiting\n", inputs_filename);
    exit(1);
  }

  /* FSM finished successfully */
  exit(0);
}
