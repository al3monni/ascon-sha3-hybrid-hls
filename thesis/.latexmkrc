# latexmk configuration for the thesis
# pdfLaTeX + biber (latexmk detects biblatex and runs biber automatically)
$pdf_mode = 1;
$pdflatex = 'pdflatex -interaction=nonstopmode -synctex=1 -file-line-error %O %S';
