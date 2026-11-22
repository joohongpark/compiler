int main() {
    if (true && false) return 1;
    if (false || false) return 2;
    if (!(1 < 2) || 2 < 1) return 3;
    if (1 < 2 && 2 < 3) if (3 < 4 && 4 < 5) return 9;
    return 4;
}
