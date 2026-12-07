# User documentation recovery notes (2026-12-05)

Manual transcription of USER_DOC.pdf, pages 2–5, from contrast-enhanced embedded photographs. Repeated page headings and overlapping lines removed; whitespace and indentation normalised. Original wording, capitalisation, apparent typo "insrtuctions", and repeated numbering (15) retained. No modernisation of PRIMOS instructions.

Page 1 is the spooler banner, preserved in the PDF: pathname `<CSDA>ZZ>ZZSTUD>USERDOC.DATA`; modified 5 June 1987 09:15:00; spooled 5 June 1987 11:40:44; label PRT007. The printed timestamp for Started appears to precede Spooled; no attempt has been made to reconcile it.

Step 17 reproduces visible printer control text `[4 w` and `[0 w` literally, not raw ESC bytes. Exact control bytes, spacing, and minor punctuation should be checked against the original printout. The systems documentation identifies these as condensed-mode escape sequences. Step 21 uses `-FTN`, consistent with the leading `1` pagination instructions.

The original guide calls the run script ADV.CPL and the build script ROTA_V3.CPL. Recovered copies in this archive are named RUN_ROTA.CPL and COMPILE_ROTA.CPL respectively; the original filenames are retained in the transcription. The guide explicitly describes the need for source modifications beyond five sites despite the ten-site input limit. No code has been changed or executed.
