package validation

import (
	"strconv"
)

//Check if input is valid

type ValidationError struct {
	Message string
}

func (e *ValidationError) Error() string {
	return e.Message
}

func Grade(input string) (float64, error) {
	grade, err := strconv.ParseFloat(input, 64)
	if err != nil || grade < 1.0 || grade > 6.0 {
		return 0, &ValidationError{Message: "Grade has to be between 1 and 6"}
	}
	return grade, nil
}

func Name(input string) (string, error) {
	if input == "" {
		return "", &ValidationError{Message: "Name can't be empty"}
	}
	return input, nil
}

func Weight(input string) (float64, error) {
	weight, err := strconv.ParseFloat(input, 64)
	if err != nil || weight <= 0 {
		return 0, &ValidationError{Message: "Weight has to be a number bigger than 0"}
	}
	return weight, nil
}

func ValidateSelection(selection, lenght int) (int, error) {
	if selection < 1 || selection > lenght {
		return 0, &ValidationError{Message: "Selection is out of bounds"}
	}

	return selection, nil
}
