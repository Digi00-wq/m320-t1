package grades

import "errors"

type Grade struct {
	name      string
	baseGrade float64
	weight    float64
}
type Subject struct {
	name   string
	grades []Grade
}
type School struct {
	name     string
	subjects []Subject
}

func NewGrade(name string, baseGrade, weight float64) Grade {
	return Grade{name: name, baseGrade: baseGrade, weight: weight}
}

func NewSubject(name string, grades ...Grade) Subject {
	return Subject{name: name, grades: grades}
}

func (s *School) SetName(name string) {
	s.name = name
}
func (s *School) GetName() string {
	return s.name
}
func (s *School) ClearSubjects() {
	var newSubject []Subject
	s.subjects = newSubject
}
func (s *School) AddSubject(subject Subject) {
	s.subjects = append(s.subjects, subject)
}

func (s *School) GetSubjects() *[]Subject {
	return &s.subjects
}

func (s School) GetSubject(name string) (*Subject, error) {
	for i := range s.subjects {
		if s.subjects[i].name == name {
			return &s.subjects[i], nil
		}
	}
	return nil, errors.New("Name not found")
}
func (s School) GetSubjectById(id int) (*Subject, error) {
	if id >= len(s.subjects) || id < 0 {
		return nil, errors.New("Id out of bounds")
	}
	return &s.subjects[id], nil

}

func (s *Subject) SetName(name string) {
	s.name = name
}
func (s *Subject) GetName() string {
	return s.name
}

func (s *Subject) ClearGrades() {
	var newGrade []Grade
	s.grades = newGrade
}
func (s *Subject) AddGrade(subject Grade) {
	s.grades = append(s.grades, subject)
}

func (s *Subject) GetGrades() *[]Grade {
	return &s.grades
}

func (s *Subject) GetGrade(name string) (*Grade, error) {
	for i := range s.grades {
		if s.grades[i].name == name {
			return &s.grades[i], nil
		}
	}
	return nil, errors.New("Name not found")
}
func (s Subject) GetGradeById(id int) (*Grade, error) {
	if id >= len(s.grades) || id < 0 { // id starts from 0
		return nil, errors.New("Id out of bounds")
	}
	return &s.grades[id], nil

}

func (g Grade) GetName() string {
	return g.name
}

func (g *Grade) SetName(name string) {
	g.name = name
}

func (g Grade) GetBaseGrade() float64 {
	return g.baseGrade
}

func (g *Grade) SetBaseGrade(baseGrade float64) {
	g.baseGrade = baseGrade
}

func (g Grade) GetWeight() float64 {
	return g.weight
}

func (g *Grade) SetWeight(weight float64) {
	g.weight = weight
}
