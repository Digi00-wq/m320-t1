package app

import (
	"d3diego/internal/grades"
	"d3diego/internal/input"
	"d3diego/internal/output"
	"d3diego/internal/validation"
	"os"
)

// menu loop
func Run() {
	var school grades.School
	initValues(&school)
	for {
		manageSchool(&school)
	}

}

func initValues(school *grades.School) {
	school.SetName("TBZ")
	school.ClearSubjects()

	school.AddSubject(grades.NewSubject("M320 Objektorientiert programmieren",
		grades.NewGrade("LB1 Theorie", 5.0, 1),
		grades.NewGrade("LB2 Projekt", 5.5, 2),
	))
	school.AddSubject(grades.NewSubject("M164 Datenbanken erstellen",
		grades.NewGrade("Test SQL Grundlagen", 4.5, 1),
		grades.NewGrade("Test Normalisierung", 5.0, 1),
		grades.NewGrade("Projektarbeit", 5.5, 1),
	))
	school.AddSubject(grades.NewSubject("M231 Datenschutz und Datensicherheit",
		grades.NewGrade("Test", 5.0, 1),
		grades.NewGrade("Vortrag", 5.5, 0.5),
	))
	school.AddSubject(grades.NewSubject("ABU",
		grades.NewGrade("Sprache", 4.5, 1),
		grades.NewGrade("Gesellschaft", 5.0, 1),
		grades.NewGrade("Vertiefungsarbeit", 5.0, 2),
	))
	school.AddSubject(grades.NewSubject("Sport",
		grades.NewGrade("Ausdauer", 6.0, 1),
	))
}

func manageSchool(school *grades.School) {
	for {
		list := []string{"List subjects", "List school avreage", "Select subject", "Add subject", "Exit Programm"}
		output.Println("School: " + school.GetName())
		output.Println("Select one of the following:\n")
		output.PrintListWithNumbers(list)
		output.Print("Enter your number: ")
		cliInput, err := input.ReadInt()
		output.PrintLineBreak()
		if err != nil {
			output.Println(err.Error())
			continue
		}
		cliInput, err = validation.ValidateSelection(cliInput, len(list))
		if err != nil {
			output.Println(err.Error())
			continue
		}

		switch cliInput {
		case 1: // List subjects
			output.PrintSubjects(*school.GetSubjects())
			output.PrintLineBreak()
		case 2: // List school avreage
			output.Println(school.GetAvreage())
			output.PrintLineBreak()
		case 3: // Select subject
			output.PrintSubjects(*school.GetSubjects())
			output.Print("Enter your number: ")
			cliInput, err := input.ReadInt()
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			cliInput, err = validation.ValidateSelection(cliInput, len(*school.GetSubjects()))
			if err != nil {
				output.Println(err.Error())
				continue
			}
			subject, err := school.GetSubjectById(cliInput - 1)
			if err != nil {
				output.Println(err.Error())
				continue
			}
			manageSubject(subject)
		case 4: // Add subject
			output.Print("Enter the subject name: ")
			name, err := validation.Name(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			school.AddSubject(grades.NewSubject(name))
		case 5: // Exit Programm
			os.Exit(0)
		}
	}
}

func manageSubject(subject *grades.Subject) {
	for {
		list := []string{"List grades", "Show subject avreage", "Select grade", "Add grade", "Rename subject", "Go back to school"}
		output.Println("Subject: " + subject.GetName())
		output.Println("Select one of the following:\n")
		output.PrintListWithNumbers(list)
		output.Print("Enter your number: ")
		cliInput, err := input.ReadInt()
		output.PrintLineBreak()
		if err != nil {
			output.Println(err.Error())
			continue
		}
		cliInput, err = validation.ValidateSelection(cliInput, len(list))
		if err != nil {
			output.Println(err.Error())
			continue
		}

		switch cliInput {
		case 1: // List grades
			output.PrintGrades(*subject.GetGrades())
			output.PrintLineBreak()
		case 2: // Show subject avreage
			output.Println(subject.GetAvreage())
			output.PrintLineBreak()
		case 3: // Select grade
			output.PrintGrades(*subject.GetGrades())
			output.Print("Enter your number: ")
			cliInput, err := input.ReadInt()
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			cliInput, err = validation.ValidateSelection(cliInput, len(*subject.GetGrades()))
			if err != nil {
				output.Println(err.Error())
				continue
			}
			grade, err := subject.GetGradeById(cliInput - 1)
			if err != nil {
				output.Println(err.Error())
				continue
			}
			manageGrade(grade)
		case 4: // Add grade
			output.Print("Enter the grade name: ")
			name, err := validation.Name(input.ReadString())
			if err != nil {
				output.PrintLineBreak()
				output.Println(err.Error())
				continue
			}
			output.Print("Enter the grade: ")
			baseGrade, err := validation.Grade(input.ReadString())
			if err != nil {
				output.PrintLineBreak()
				output.Println(err.Error())
				continue
			}
			output.Print("Enter the weight: ")
			weight, err := validation.Weight(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			subject.AddGrade(grades.NewGrade(name, baseGrade, weight))
		case 5: // Rename subject
			output.Print("Enter the new subject name: ")
			name, err := validation.Name(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			subject.SetName(name)
		case 6: // Go back to school
			return
		}
	}
}

func manageGrade(grade *grades.Grade) {
	for {
		list := []string{"Show grade", "Change name", "Change grade", "Change weight", "Go back to subject"}
		output.Println("Grade: " + grade.GetName())
		output.Println("Select one of the following:\n")
		output.PrintListWithNumbers(list)
		output.Print("Enter your number: ")
		cliInput, err := input.ReadInt()
		output.PrintLineBreak()
		if err != nil {
			output.Println(err.Error())
			continue
		}
		cliInput, err = validation.ValidateSelection(cliInput, len(list))
		if err != nil {
			output.Println(err.Error())
			continue
		}

		switch cliInput {
		case 1: // Show grade
			output.PrintGrades([]grades.Grade{*grade})
			output.PrintLineBreak()
		case 2: // Change name
			output.Print("Enter the new grade name: ")
			name, err := validation.Name(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			grade.SetName(name)
		case 3: // Change grade
			output.Print("Enter the new grade: ")
			baseGrade, err := validation.Grade(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			grade.SetBaseGrade(baseGrade)
		case 4: // Change weight
			output.Print("Enter the new weight: ")
			weight, err := validation.Weight(input.ReadString())
			output.PrintLineBreak()
			if err != nil {
				output.Println(err.Error())
				continue
			}
			grade.SetWeight(weight)
		case 5: // Go back to subject
			return
		}
	}
}
