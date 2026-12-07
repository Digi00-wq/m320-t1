package input

import (
	"bufio"
	"os"
	"strconv"
	"strings"
)

// Read input from the console
var reader = bufio.NewReader(os.Stdin)

func ReadString() string {
	line, _ := reader.ReadString('\n')
	return strings.TrimSpace(line)
}

func ReadInt() (int, error) {
	return strconv.Atoi(ReadString())
}
