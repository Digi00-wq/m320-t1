package grades

import "math"

// calculate avreages, required grade logic

func (g Grade) GetGrade() (grade, weight float64) {
	return g.baseGrade * g.weight, g.weight
}

func (s Subject) GetAvreage() float64 {
	var score float64 = 0
	var weight float64 = 0
	for i := range s.grades {
		newScore, newWeight := s.grades[i].GetGrade()
		score += newScore
		weight += newWeight
	}
	if weight == 0 {
		return 0
	}
	return math.Round(100*score/weight) / 100
}

func (s School) GetAvreage() float64 {
	var score float64 = 0
	var weight float64 = 0
	for i := range s.subjects {
		if len(s.subjects[i].grades) == 0 {
			continue
		}
		newScore := s.subjects[i].GetAvreage()
		score += newScore
		weight += 1
	}
	if weight == 0 {
		return 0
	}
	return math.Round(100*score/weight) / 100
}
