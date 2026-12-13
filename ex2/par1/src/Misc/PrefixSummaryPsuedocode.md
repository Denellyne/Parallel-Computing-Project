psuedocode:
given 
 char m[r][c];
 char target // target is 'F' or 'R'
init p
 short p[r+1][c+1] <--- 0 for every element
 
 for i=1 in r+1: //rows
  for j=1 in c+1: // cols
   p[i][j] = p[i-1][j] + p[i][j-1]
           - p[i-1][j-1] + (m[i-1][j-1]==target)? 1:0

function query(upperR, leftC, bottomR, rightC):
 // upperR, leftC, bottomR, rightC are coordinates relative to m
 // in p we adjust for the offset caused by padding (+1)
 return   p[bottomR+1][rightC+1] 
        - p[upperR+1-1][rightC+1]
        - p[bottomR+1][leftC+1-1]
        + p[upperR][leftC]

matrix of ints
 1  2 -1 -3  4  2  0  1
 3 -2  4  5 -3 -1  1  0
 0  1 -3  1  3  2  4 -2
-1  3  4  7 -2  0  1  3
 3  4  2  4 -7 -1  3  0
-5  4  1 -2  3 -4  3  3

prefix summary
 0  0  0  0  0  0  0  0  0
 0  1  3  2 -1  3  5  5  6
 0  4  4  7  9 10 11 12 13
 0  4  5  5  8 12 15 20 19
 0  3  7 11 21 23 26 32 34
 0  6 14 20 34 29 31 40 42
 0  1 13 20 32 30 28 40 45

matrix of char
'*','_','R','_','F',
'F','_','_','_','F',
'_','_','_','_','*',
'R','_','_','_','_',
'R','_','_','_','F',

target = 'F'
mapping if m[i][j]==target then 1 else 0
0  0  0  0  1
1  0  0  0  1
0  0  0  0  0
0  0  0  0  0
0  0  0  0  1

p 
0  0  0  0  0  0
0  0  0  0  0  1
0  1  1  1  1  3
0  1  1  1  1  4
0  1  1  1  1  4
0  1  1  1  1  5