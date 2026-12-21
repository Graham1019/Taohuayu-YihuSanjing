#version 330 core
in float detailField;
void main(){if(detailField<0.)discard;}
