class Fraction {
    int num;
    int den;

    Fraction(int num, int den) {
        if (den < 0) {
            num = -num;
            den = -den;
        }
        int g = Prog.gcd(num, den);
        this.num = g == 0 ? 0 : num / g;
        this.den = g == 0 ? 1 : den / g;
    }

    Fraction plus(Fraction o) {
        return new Fraction(num * o.den + o.num * den, den * o.den);
    }

    Fraction minus(Fraction o) {
        return new Fraction(num * o.den - o.num * den, den * o.den);
    }

    Fraction times(Fraction o) {
        return new Fraction(num * o.num, den * o.den);
    }

    Fraction over(Fraction o) {
        return new Fraction(num * o.den, den * o.num);
    }

    int compare(Fraction o) {
        int left = num * o.den;
        int right = o.num * den;
        return left < right ? -1 : left > right ? 1 : 0;
    }

    String text() {
        return den == 1 ? "" + num : num + "/" + den;
    }
}

public class Prog {
    static int gcd(int a, int b) {
        if (a < 0) {
            a = -a;
        }
        if (b < 0) {
            b = -b;
        }
        while (b != 0) {
            int t = a % b;
            a = b;
            b = t;
        }
        return a;
    }

    static Fraction harmonic(int n) {
        Fraction sum = new Fraction(0, 1);
        for (int k = 1; k <= n; k++) {
            sum = sum.plus(new Fraction(1, k));
        }
        return sum;
    }

    static String continued(Fraction f) {
        int num = f.num;
        int den = f.den;
        String out = "[";
        boolean first = true;
        while (den != 0) {
            int whole = num / den;
            out = out + whole;
            if (first) {
                out = out + ";";
            }
            first = false;
            int rest = num - whole * den;
            num = den;
            den = rest;
            if (den != 0) {
                out = out + " ";
            }
        }
        return out + "]";
    }

    static Fraction largest(Fraction a, Fraction b, Fraction c) {
        Fraction best = a;
        if (b.compare(best) > 0) {
            best = b;
        }
        if (c.compare(best) > 0) {
            best = c;
        }
        return best;
    }

    public static void run() {
        Fraction half = new Fraction(1, 2);
        Fraction third = new Fraction(2, -6);
        System.out.println(half.text() + " " + third.text() + " " + new Fraction(10, 4).text() + " " + new Fraction(0, 7).text());
        System.out.println(half.plus(third).text() + " " + half.minus(third).text() + " " + half.times(third).text() + " " + half.over(third).text());
        String h = "";
        for (int n = 1; n <= 6; n++) {
            h = h + harmonic(n).text() + " ";
        }
        System.out.println(h);
        System.out.println(continued(new Fraction(415, 93)) + " " + continued(new Fraction(7, 1)) + " " + continued(new Fraction(13, 8)));
        Fraction big = largest(new Fraction(3, 7), new Fraction(5, 12), new Fraction(4, 9));
        System.out.println(big.text() + " " + half.compare(new Fraction(3, 6)) + " " + third.compare(half));
    }
}
