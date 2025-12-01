#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_BOOKS 1000
#define MAX_BORROWS 2000
#define PAGE_SIZE 10

/* ===================== Data Structures ===================== */

/* Cau truc ngay thang nam */
typedef struct {
    int day;
    int month;
    int year;
} Date;

/* Cau truc thong tin sach */
typedef struct {
    int bookId;
    char title[50];
    char author[50];
    int publishYear;
    int quantity; /* so luong con trong kho */
} Book;

/* Cau truc phieu muon */
typedef struct {
    int borrowId;
    int bookId;
    Date borrowDate;
    Date borrowReturn; /* co the trong neu chua tra: bieu dien bang {0,0,0} */
    char borrowerName[50];
    int status; /* 0: da tra, 1: dang muon (mac dinh 1) */
} Borrow;

/* ===================== Globals ===================== */

Book books[MAX_BOOKS];
int bookCount = 0;
Borrow borrows[MAX_BORROWS];
int borrowCount = 0;

int nextBookId = 1;
int nextBorrowId = 1;

/* ===================== Utility ===================== */

/* Xoa buffer nhap (khong su dung thuong khi dung fgets) */
void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

/* trim khoang trang dau/cuoi cua chuoi (inplace) */
void trim_inplace(char *s) {
    if (!s) return;
    /* trim leading */
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    /* trim trailing */
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[len - 1] = '\0';
        len--;
    }
}

/* Kiem tra nam nhuan */
int isLeapYear(int year) {
    return (year % 400 == 0) || ((year % 4 == 0) && (year % 100 != 0));
}

/* So ngay trong thang */
int daysInMonth(int month, int year) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12: return 31;
        case 4: case 6: case 9: case 11: return 30;
        case 2: return isLeapYear(year) ? 29 : 28;
        default: return 0;
    }
}

/* Kiem tra ngay hop le */
int isValidDate(int day, int month, int year) {
    if (year < 1900) return 0;
    if (month < 1 || month > 12) return 0;
    int dim = daysInMonth(month, year);
    if (day < 1 || day > dim) return 0;
    return 1;
}

/* So sanh hai ngay: tra ve -1 neu a < b, 0 neu bang, 1 neu a > b */
int compareDate(Date a, Date b) {
    if (a.year != b.year) return a.year < b.year ? -1 : 1;
    if (a.month != b.month) return a.month < b.month ? -1 : 1;
    if (a.day != b.day) return a.day < b.day ? -1 : 1;
    return 0;
}

/* Tao ngay rong */
Date makeEmptyDate() {
    Date d; d.day = 0; d.month = 0; d.year = 0; return d;
}

/* Kiem tra ngay co rong hay khong */
int isEmptyDate(Date d) {
    return d.day == 0 && d.month == 0 && d.year == 0;
}

/* ===================== Nhap so nguyen chinh xac ===================== */

/* Doc mot dong, trim, kiem tra rong, chuyen thanh int va kiem tra */
int readInt(const char *prompt) {
    char buf[256];
    long val;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) {
            /* fgets that bai (EOF) */
            printf("Loi doc du lieu. Vui long thu lai.\n");
            clearInputBuffer();
            continue;
        }
        trim_inplace(buf);
        if (strlen(buf) == 0) {
            printf("Gia tri rong. Nhap lai.\n");
            continue;
        }
        char *endptr = NULL;
        val = strtol(buf, &endptr, 10);
        /* endptr co the tro vao 1 chuoi cac khoang trang neu chua trim, chung ta da trim roi */
        if (endptr == buf) {
            printf("Gia tri khong phai so nguyen. Nhap lai.\n");
            continue;
        }
        /* bo qua khoang trang sau con lai (bao dam khong con ky tu la) */
        while (*endptr && isspace((unsigned char)*endptr)) endptr++;
        if (*endptr != '\0') {
            printf("Gia tri khong hop le (chua ky tu khong phai so). Nhap lai.\n");
            continue;
        }
        return (int)val;
    }
}

/* Doc so nguyen trong khoang [minVal, maxVal] */
int readIntInRange(const char *prompt, int minVal, int maxVal) {
    int x;
    while (1) {
        x = readInt(prompt);
        if (x < minVal || x > maxVal) {
            printf("Gia tri phai trong khoang %d den %d. Nhap lai.\n", minVal, maxVal);
            continue;
        }
        return x;
    }
}

/* Doc chuoi khong duoc de trong */
void readStringNonEmpty(const char *prompt, char *out, size_t outSize) {
    char buf[512];
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) {
            printf("Loi doc du lieu. Vui long thu lai.\n");
            clearInputBuffer();
            continue;
        }
        trim_inplace(buf);
        if (strlen(buf) == 0) {
            printf("Chuoi khong duoc de trong. Nhap lai.\n");
            continue;
        }
        if (strlen(buf) >= outSize) {
            printf("Chuoi qua dai (toi da %zu ky tu). Nhap lai.\n", outSize - 1);
            continue;
        }
        strncpy(out, buf, outSize - 1);
        out[outSize - 1] = '\0';
        return;
    }
}

/* Doc ngay tu nguoi dung */
Date readDate(const char *label) {
    Date d;
    while (1) {
        int day = readIntInRange("  Nhap ngay (1-31): ", 1, 31);
        int month = readIntInRange("  Nhap thang (1-12): ", 1, 12);
        int year = readInt("  Nhap nam (>=1900): ");
        if (year < 1900) {
            printf("  Nam phai >= 1900. Nhap lai.\n");
            continue;
        }
        if (!isValidDate(day, month, year)) {
            printf("  Ngay khong hop le cho thang/nam. Nhap lai.\n");
            continue;
        }
        d.day = day; d.month = month; d.year = year;
        break;
    }
    return d;
}

/* Chuyen chuoi thanh chu thuong (phu hop voi tim kiem) */
void toLowerStr(const char *src, char *dst, size_t dstSize) {
    size_t i;
    for (i = 0; i < dstSize - 1 && src[i]; i++) {
        dst[i] = (char)tolower((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

/* ===================== Book Helpers ===================== */

/* Tim index sach theo bookId */
int findBookIndexById(int bookId) {
    for (int i = 0; i < bookCount; i++) {
        if (books[i].bookId == bookId) return i;
    }
    return -1;
}

/* Kiem tra tieu de da ton tai (khong phan biet hoa thuong) */
int isTitleExists(const char *title) {
    char tNorm[256];
    toLowerStr(title, tNorm, sizeof(tNorm));
    for (int i = 0; i < bookCount; i++) {
        char cur[256];
        toLowerStr(books[i].title, cur, sizeof(cur));
        if (strcmp(cur, tNorm) == 0) return 1;
    }
    return 0;
}

/* ===================== Borrow Helpers ===================== */

/* Tim index phieu muon theo borrowId */
int findBorrowIndexById(int borrowId) {
    for (int i = 0; i < borrowCount; i++) {
        if (borrows[i].borrowId == borrowId) return i;
    }
    return -1;
}

/* Kiem tra co phieu muon dang hoat dong cho sach hay khong */
int hasActiveBorrowForBook(int bookId) {
    for (int i = 0; i < borrowCount; i++) {
        if (borrows[i].bookId == bookId && borrows[i].status == 1) return 1;
    }
    return 0;
}

/* ===================== Persistence ===================== */

/* Luu du lieu ra file */
void saveData() {
    FILE *f;

    /* luu books */
    f = fopen("books.dat", "w");
    if (f) {
        fprintf(f, "%d\n", bookCount);
        for (int i = 0; i < bookCount; i++) {
            fprintf(f, "%d\t%s\t%s\t%d\t%d\n",
                    books[i].bookId,
                    books[i].title,
                    books[i].author,
                    books[i].publishYear,
                    books[i].quantity);
        }
        
        fclose(f);
    }

    /* luu borrows */
    f = fopen("borrows.dat", "w");
    if (f) {
        fprintf(f, "%d\n", borrowCount);
        for (int i = 0; i < borrowCount; i++) {
            fprintf(f, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%d\n",
                    borrows[i].borrowId,
                    borrows[i].bookId,
                    borrows[i].borrowDate.day,
                    borrows[i].borrowDate.month,
                    borrows[i].borrowDate.year,
                    borrows[i].borrowReturn.day,
                    borrows[i].borrowReturn.month,
                    borrows[i].borrowReturn.year,
                    borrows[i].borrowerName,
                    borrows[i].status);
        }
       
        fclose(f);
    }
}

void loadData() {
    FILE *f;

    /* tai books */
    f = fopen("books.dat", "r");
    if (f) {
        if (fscanf(f, "%d\n", &bookCount) == 1) {
            for (int i = 0; i < bookCount; i++) {
                char line[512];
                if (!fgets(line, sizeof(line), f)) break;

                size_t L = strlen(line);
                if (L > 0 && line[L - 1] == '\n') line[L - 1] = '\0';

                int id, py, q;
                char title[256], author[256];

                int scanned = sscanf(line,
                        "%d\t%[^\t]\t%[^\t]\t%d\t%d",
                        &id, title, author, &py, &q);

                if (scanned == 5) {
                    books[i].bookId = id;
                    strncpy(books[i].title, title, sizeof(books[i].title)-1);
                    books[i].title[sizeof(books[i].title)-1] = '\0';
                    strncpy(books[i].author, author, sizeof(books[i].author)-1);
                    books[i].author[sizeof(books[i].author)-1] = '\0';
                    books[i].publishYear = py;
                    books[i].quantity = q;
                }
            }
        } else {
            bookCount = 0;
        }
        fclose(f);
    }

    /* tai borrows */
    f = fopen("borrows.dat", "r");
    if (f) {
        if (fscanf(f, "%d\n", &borrowCount) == 1) {
            for (int i = 0; i < borrowCount; i++) {
                char line[1024];
                if (!fgets(line, sizeof(line), f)) break;

                size_t L = strlen(line);
                if (L > 0 && line[L - 1] == '\n') line[L - 1] = '\0';

                int bid, bookId, bd,bm,by, rd,rm,ry, st;
                char borrower[256];

                int scanned = sscanf(line,
                    "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%[^\t]\t%d",
                    &bid, &bookId, &bd,&bm,&by, &rd,&rm,&ry,
                    borrower, &st);

                if (scanned == 10) {
                    borrows[i].borrowId = bid;
                    borrows[i].bookId = bookId;
                    borrows[i].borrowDate.day = bd;
                    borrows[i].borrowDate.month = bm;
                    borrows[i].borrowDate.year = by;
                    borrows[i].borrowReturn.day = rd;
                    borrows[i].borrowReturn.month = rm;
                    borrows[i].borrowReturn.year = ry;
                    strncpy(borrows[i].borrowerName, borrower, sizeof(borrows[i].borrowerName)-1);
                    borrows[i].borrowerName[sizeof(borrows[i].borrowerName)-1] = '\0';
                    borrows[i].status = st;
                }
            }
        } else {
            borrowCount = 0;
        }
        fclose(f);
    }

    
     
    nextBookId = 1;
    for (int i = 0; i < bookCount; i++)
        if (books[i].bookId >= nextBookId)
            nextBookId = books[i].bookId + 1;

    nextBorrowId = 1;
    for (int i = 0; i < borrowCount; i++)
        if (borrows[i].borrowId >= nextBorrowId)
            nextBorrowId = borrows[i].borrowId + 1;
}


/* ===================== Functional Implementations ===================== */

/* F01: Them nhieu sach */
void addBook() {
    while (1) {
        if (bookCount >= MAX_BOOKS) {
            printf("Kho sach da day.\n");
            return;
        }

        Book b;
        b.bookId = nextBookId++;
        printf("\nThem sach moi (bookId=%d)\n", b.bookId);

        while (1) {
            readStringNonEmpty("Nhap tieu de (title): ", b.title, sizeof(b.title));
            if (isTitleExists(b.title)) {
                printf("Tieu de da ton tai. Nhap lai.\n");
                continue;
            }
            break;
        }

        readStringNonEmpty("Nhap tac gia: ", b.author, sizeof(b.author));

        while (1) {
            b.publishYear = readInt("Nhap nam xuat ban (>=1900): ");
            if (b.publishYear < 1900) {
                printf("Nam khong hop le. Nhap lai.\n");
                continue;
            }
            break;
        }

        while (1) {
            b.quantity = readInt("Nhap so luong (>=0): ");
            if (b.quantity < 0) {
                printf("So luong khong hop le. Nhap lai.\n");
                continue;
            }
            break;
        }

        books[bookCount++] = b;
        saveData();
        printf("Da them sach.\n");

        char c;
        printf("Ban co muon them sach tiep? (y/n): ");
	    scanf(" %c", &c);

        /* Clear buffer stdin */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);

        if (c != 'y' && c != 'Y')
    break;

    }
}


/* F02: Cap nhat thong tin sach */
void updateBook() {
    int id = readInt("Nhap bookId can cap nhat: ");
    int idx = findBookIndexById(id);
    if (idx < 0) {
        printf("Khong tim thay sach voi ID nay.\n");
        return;
    }

    Book *b = &books[idx];
    printf("Cap nhat sach (bookId=%d)\n", b->bookId);

    /* title */
    while (1) {
        char newTitle[50];
        readStringNonEmpty("Nhap tieu de moi (title): ", newTitle, sizeof(newTitle));
        if (strcmp(newTitle, b->title) != 0 && isTitleExists(newTitle)) {
            printf("Tieu de sach da ton tai. Vui long nhap tieu de khac.\n");
            continue;
        }
        strncpy(b->title, newTitle, sizeof(b->title)-1);
        b->title[sizeof(b->title)-1] = '\0';
        break;
    }

    /* author */
    char newAuthor[50];
    readStringNonEmpty("Nhap tac gia moi (author): ", newAuthor, sizeof(newAuthor));
    strncpy(b->author, newAuthor, sizeof(b->author)-1);
    b->author[sizeof(b->author)-1] = '\0';

    /* publishYear */
    while (1) {
        int py = readInt("Nhap nam xuat ban moi (>=1900): ");
        if (py < 1900) {
            printf("Nam xuat ban phai >= 1900. Nhap lai.\n");
            continue;
        }
        b->publishYear = py;
        break;
    }

    /* quantity */
    while (1) {
        int q = readInt("Nhap so luong moi (>=0): ");
        if (q < 0) {
            printf("So luong phai >= 0. Nhap lai.\n");
            continue;
        }
        b->quantity = q;
        break;
    }

    printf("Da cap nhat sach thanh cong.\n");
    saveData();
}

/* Hien thi 1 sach */
void printBook(const Book *b) {
    printf("ID: %d | Title: %s | Author: %s | Year: %d | Qty: %d\n",
           b->bookId, b->title, b->author, b->publishYear, b->quantity);
}

/* F03: Hien thi danh sach  (phan trang) */
void listBooksPaged() {
    if (bookCount == 0) {
        printf("Danh sach sach trong.\n");
        return;
    }
    int currentPage = 0; /* 0-based */
    int totalPages = (bookCount + PAGE_SIZE - 1) / PAGE_SIZE;

    while (1) {
        int start = currentPage * PAGE_SIZE;
        int end = start + PAGE_SIZE;
        if (end > bookCount) end = bookCount;

        printf("\n--- Trang %d/%d ---\n", currentPage + 1, totalPages);
        for (int i = start; i < end; i++) {
            printBook(&books[i]);
        }

        printf("\nLua chon: 1- Trang truoc  |  2- Quay lai menu  |  3- Trang tiep\n");
        int choice = readIntInRange("Nhap lua chon (1-3): ", 1, 3);
        if (choice == 2) break;
        else if (choice == 1) {
            if (currentPage > 0) currentPage--;
            else printf("Day la trang dau.\n");
        } else if (choice == 3) {
            if (currentPage < totalPages - 1) currentPage++;
            else printf("Day la trang cuoi.\n");
        }
    }
}

/* F04: Xoa thong tin sach */
void deleteBook() {
    int id = readInt("Nhap bookId can xoa: ");
    int idx = findBookIndexById(id);
    if (idx < 0) {
        printf("Khong tim thay sach voi ID nay.\n");
        return;
    }
    if (hasActiveBorrowForBook(id)) {
        printf("Khong the xoa sach vi co nguoi dang muon.\n");
        return;
    }
    /* dich trai phan tu de xoa */
    for (int i = idx; i < bookCount - 1; i++) {
        books[i] = books[i + 1];
    }
    bookCount--;
    printf("Da xoa sach.\n");
    saveData();
}

/* F05: Tim kiem sach (tim kiem tuong doi theo tieu de, case-insensitive) */
void searchBooksByTitle() {
    char keyword[50];
    readStringNonEmpty("Nhap ten sach muon tim: ", keyword, sizeof(keyword));
    char keyNorm[256];
    toLowerStr(keyword, keyNorm, sizeof(keyNorm));
    int found = 0;
    for (int i = 0; i < bookCount; i++) {
        char tnorm[256];
        toLowerStr(books[i].title, tnorm, sizeof(tnorm));
        if (strstr(tnorm, keyNorm) != NULL) {
            printBook(&books[i]);
            found = 1;
        }
    }
    if (!found) printf("Khong tim thay sach phu hop.\n");
}

/* Hien thi 1 phieu muon */
void printBorrow(const Borrow *br) {
    /* tim tieu de sach (neu co) */
    int idx = findBookIndexById(br->bookId);
    const char *title = (idx >= 0) ? books[idx].title : "--unknown--";
    printf("BorrowID: %d | BookID: %d | Title: %s | Borrower: %s | Ngay muon: %02d/%02d/%04d | ",
           br->borrowId, br->bookId, title, br->borrowerName,
           br->borrowDate.day, br->borrowDate.month, br->borrowDate.year);
    if (isEmptyDate(br->borrowReturn)) {
        printf("Ngay tra: --/--/---- | ");
    } else {
        printf("Ngay tra: %02d/%02d/%04d | ",
               br->borrowReturn.day, br->borrowReturn.month, br->borrowReturn.year);
    }
    printf("Trang thai: %s\n", br->status == 0 ? "da tra" : "dang muon");
}

/* F06: Them moi phieu muon */
void addBorrow() {
    if (borrowCount >= MAX_BORROWS) {
        printf("Danh sach phieu muon da day.\n");
        return;
    }
    Borrow br;
    br.borrowId = nextBorrowId++;
    printf("Them phieu muon moi (borrowId=%d)\n", br.borrowId);

    /* bookId */
    int bookId = readInt("Nhap bookId muon: ");
    int bIdx = findBookIndexById(bookId);
    if (bIdx < 0) {
        printf("Khong tim thay sach voi bookId nay.\n");
        return;
    }
    if (books[bIdx].quantity <= 0) {
        printf("Sach hien het hang, khong the tao phieu muon.\n");
        return;
    }
    br.bookId = bookId;

    /* borrowerName */
    readStringNonEmpty("Nhap ten nguoi muon: ", br.borrowerName, sizeof(br.borrowerName));

    /* borrowDate */
    printf("Nhap thoi gian muon:\n");
    br.borrowDate = readDate("Ngay muon");

    /* borrowReturn (mac dinh trong khi dang muon) */
    br.borrowReturn = makeEmptyDate();

    /* status */
    br.status = 1; /* mac dinh dang muon */

    /* Cap nhat so luong sach */
    books[bIdx].quantity -= 1;

    borrows[borrowCount++] = br;
    printf("Da tao phieu muon va cap nhat so luong sach.\n");
    saveData();
}

/* F07: Tra sach */
void returnBorrow() {
    int borrowId = readInt("Nhap borrowId phieu muon can tra: ");
    int idx = findBorrowIndexById(borrowId);
    if (idx < 0) {
        printf("Khong tim thay phieu muon.\n");
        return;
    }
    Borrow *br = &borrows[idx];
    if (br->status == 0) {
        printf("Phieu muon nay da duoc tra truoc do.\n");
        return;
    }

    printf("Nhap thoi gian tra:\n");
    Date ret = readDate("Ngay tra");
    if (compareDate(ret, br->borrowDate) < 0) {
        printf("Thoi gian tra phai sau hoac bang ngay muon.\n");
        return;
    }

    br->borrowReturn = ret;
    br->status = 0;

    /* tang lai so luong sach */
    int bIdx = findBookIndexById(br->bookId);
    if (bIdx >= 0) {
        books[bIdx].quantity += 1;
    }

    printf("Da cap nhat tra sach thanh cong.\n");
    saveData();
}

/* F08: Hien thi danh sach phieu muon (phan trang) */
void listBorrowsPaged() {
    if (borrowCount == 0) {
        printf("Danh sach phieu muon trong.\n");
        return;
    }
    int currentPage = 0;
    int totalPages = (borrowCount + PAGE_SIZE - 1) / PAGE_SIZE;

    while (1) {
        int start = currentPage * PAGE_SIZE;
        int end = start + PAGE_SIZE;
        if (end > borrowCount) end = borrowCount;

        printf("\n--- Trang %d/%d ---\n", currentPage + 1, totalPages);
        for (int i = start; i < end; i++) {
            printBorrow(&borrows[i]);
        }

        printf("\nLua chon: 1- Trang truoc  |  2- Quay lai menu  |  3- Trang tiep\n");
        int choice = readIntInRange("Nhap lua chon (1-3): ", 1, 3);
        if (choice == 2) break;
        else if (choice == 1) {
            if (currentPage > 0) currentPage--;
            else printf("Day la trang dau.\n");
        } else if (choice == 3) {
            if (currentPage < totalPages - 1) currentPage++;
            else printf("Day la trang cuoi.\n");
        }
    }
}

/* ===================== Menu ===================== */

/* In menu chinh */
void printMenu() {
    printf("\n===== QUAN LY THU VIEN  =====\n");
    printf("1. Them moi sach\n");
    printf("2. Cap nhat thong tin sach\n");
    printf("3. Hien thi danh sach  (phan trang)\n");
    printf("4. Xoa thong tin sach\n");
    printf("5. Tim kiem sach theo tieu de\n");
    printf("6. Them moi phieu muon\n");
    printf("7. Tra sach\n");
    printf("8. Hien thi danh sach phieu muon (phan trang)\n");
    printf("9. Thoat\n");
}

int main() {
    /* load du lieu tu file neu co */
    loadData();	

    while (1) {
        printMenu();
        int choice = readIntInRange("Chon chuc nang (1-9): ", 1, 9);
        switch (choice) {
            case 1: addBook(); break;
            case 2: updateBook(); break;
            case 3: listBooksPaged(); break;
            case 4: deleteBook(); break;
            case 5: searchBooksByTitle(); break;
            case 6: addBorrow(); break;
            case 7: returnBorrow(); break;
            case 8: listBorrowsPaged(); break;
            case 9:
                printf("Thoat chuong trinh. Tam biet!\n");
                saveData();
                return 0;
            default:
                printf("Lua chon khong hop le.\n");
        }
    }
    return 0;
}

