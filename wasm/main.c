static double pi = 3.141592653589793;
double wsin(double x) {
    while (x > pi)
        x -= 2 * pi;
    while (x < -pi)
        x += 2 * pi;
    double t = x, s = x;
    for (int i = 1; i < 9; i++) {
        t *= -x * x / ((2 * i) * (2 * i + 1));
        s += t;
    }
    return s;
}
double wcos(double x) { return wsin(x + pi / 2); }
double angulo(double t) {
    double a = t * 0.9;
    while (a > 2 * pi)
        a -= 2 * pi;
    return a;
}
double alpha_scroll(double y, double origem) {
    double d = y - origem;
    if (d < 0)
        d = -d;
    double a = 1 - d / 400;
    return a < 0 ? 0 : a;
}
double ponto_x(double cx, double r, double a) { return cx + r * wcos(a); }
double ponto_y(double cy, double r, double a) { return cy - r * wsin(a); }
double esfera_x(double cx, double r, double a, double b) { return cx + r * wcos(b) * wcos(a); }
double esfera_y(double cy, double r, double a, double b) {
    return cy - r * wsin(b) - 0.35 * r * wcos(b) * wsin(a);
}
