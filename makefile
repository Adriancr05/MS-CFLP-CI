# Universidad de La Laguna
# Escuela Superior de Ingeniería y Tecnología
# Grado en Ingeniería Informática
# Diseño y Análisis de Algoritmos
#
# @author Adrián Castro Rodríguez
# @since Abr 21 2026
# @desc Makefile

TARGET = MS-CFLP-CI

IDIR = include
LDIR = lib
SDIR = src
BDIR = build

CXX = g++
CXXFLAGS = -I$(IDIR) -I$(LDIR) -std=c++20 -Wall -g # -fsanitize=address

SOURCES = $(shell find $(SDIR) -name "*.cc")

OBJ = $(patsubst $(SDIR)/%.cc, $(BDIR)/%.o, $(SOURCES))
DEP = $(OBJ:.o=.d)

all: $(TARGET)

$(BDIR)/%.o: $(SDIR)/%.cc
	@mkdir -p $(dir $@)
	$(CXX) -c -MMD -MP -o $@ $< $(CXXFLAGS)

$(TARGET): $(OBJ)
	$(CXX) -o $@ $^ $(CXXFLAGS)

# Rebuild every object whose included headers have changed.
-include $(DEP)

.PHONY: clean
clean:
	rm -rf $(BDIR) $(TARGET)
