public class Prog {
    static int factorial(int n) {
        if (n <= 1) {
            return 1;
        }
        return n * factorial(n - 1);
    }

    static String repeat(String text, int times) {
        if (times == 0) {
            return "";
        }
        return text + repeat(text, times - 1);
    }

    public static void run() {
        System.out.println(factorial(6));
        System.out.println(repeat("ab", 3));
    }
}
