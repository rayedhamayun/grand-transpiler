public class Prog {
    static String show(int a, int b) {
        return a + "/" + b + "=" + (a / b) + " r" + a % b;
    }

    public static void run() {
        System.out.println(show(17, 5) + "  " + show(-17, 5));
        System.out.println(show(17, -5) + "  " + show(-17, -5));
        System.out.println(show(4, 7) + "  " + show(-4, 7) + "  " + show(0, 3));
        int x = 1000;
        x /= 7;
        x %= 13;
        x *= -9;
        x /= 4;
        System.out.println(x);
        int digits = 0;
        int n = -98765;
        while (n != 0) {
            n /= 10;
            digits++;
        }
        System.out.println(digits + " digits");
        System.out.println(-7 / 2 * 2 + -7 % 2);
    }
}
