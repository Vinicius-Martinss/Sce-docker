CC = gcc
CFLAGS = -Wall -g
SRCDIR = src
SRCS = $(filter-out src/test_%.c, $(wildcard $(SRCDIR)/*.c))
OBJDIR = build
TARGET = $(OBJDIR)/sceV3

OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SRCS))

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(OBJDIR)
	$(CC) $(OBJS) -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -I$(SRCDIR) -c $< -o $@

$(OBJDIR):
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OBJDIR)   
