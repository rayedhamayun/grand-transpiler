public class Prog {
    static boolean isEven(int n) {
        return n == 0 ? true : isOdd(n - 1);
    }

    static boolean isOdd(int n) {
        return n == 0 ? false : isEven(n - 1);
    }

    static int female(int n) {
        return n == 0 ? 1 : n - male(female(n - 1));
    }

    static int male(int n) {
        return n == 0 ? 0 : n - female(male(n - 1));
    }

    static int ackermann(int m, int n) {
        if (m == 0) {
            return n + 1;
        }
        if (n == 0) {
            return ackermann(m - 1, 1);
        }
        return ackermann(m - 1, ackermann(m, n - 1));
    }

    public static void run() {
        String parity = "";
        for (int i = 0; i < 7; i++) {
            parity = parity + (isEven(i) ? "e" : "o");
        }
        System.out.println(parity);
        String f = "";
        String m = "";
        for (int i = 0; i < 10; i++) {
            f = f + female(i) + " ";
            m = m + male(i) + " ";
        }
        System.out.println(f);
        System.out.println(m);
        System.out.println(ackermann(2, 3) + " " + ackermann(1, 5) + " " + ackermann(3, 2));
    }
}
