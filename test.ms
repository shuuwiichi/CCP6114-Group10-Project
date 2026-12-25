CREATE FILE fileOutput.txt;
MARKBOOKS;
CREATE MARKSHEET students({
    "id":"str",
    "name":"str",
    "marks":"int",
});
MARKSHEETS;
INSERT INTO students LOC 1 SET ["001","Cafe; Junior",85];
PRINT students;
LEN students;
PRINT;
MARKBOOKS extra;
UNKNOWN students;