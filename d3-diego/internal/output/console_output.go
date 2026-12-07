package output

import (
	"d3diego/internal/grades"
	"fmt"
)

//Print stuff and errors

func Print(t any) {
	fmt.Print(t)
}

func Println(t any) {
	fmt.Println(t)
}

func PrintLineBreak() {
	fmt.Println()
}

func PrintList(s []string) {
	for i := range s {
		fmt.Println(s[i])
	}
}

func PrintListWithNumbers(s []string) {
	for i := range s {
		fmt.Print(i + 1)
		fmt.Println(": " + s[i])
	}
}

func PrintSubjects(subjects []grades.Subject) {
	for i := range subjects {
		fmt.Print(i + 1)
		fmt.Println(": " + subjects[i].GetName())
		fmt.Print("\t Avreage: ")
		fmt.Println(subjects[i].GetAvreage())
	}
}

func PrintGrades(gradeList []grades.Grade) {
	for i := range gradeList {
		fmt.Print(i + 1)
		fmt.Println(": " + gradeList[i].GetName())
		fmt.Print("\t Grade: ")
		fmt.Print(gradeList[i].GetBaseGrade())
		fmt.Print("\t Weight: ")
		fmt.Println(gradeList[i].GetWeight())
	}
}
