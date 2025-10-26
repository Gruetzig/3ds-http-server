char page_start[] = "<!DOCTYPE html><html><head><title>3DS Deploy</title></head><body>"; //size 66
size_t page_start_size = 66;
char page_end[] = "</body></html>"; //size 15
size_t page_end_size = 15;
char page_entry[] = "<p><a href=\"%s%s\">%s</a></p>"; //size 29, 23 without %s

char page_notfound[] = "<!DOCTYPE html><html><head><title>3DS Deploy</title></head><body><p>%s not found.</p></body></html>";
size_t page_notfound_size = 99;