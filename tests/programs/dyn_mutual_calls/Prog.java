public class Prog {
    static boolean isEven(int n) {
        return n == 0 ? true : isOdd(n - 1);
    }

    static boolean isOdd(int n) {
        return n == 0 ? false : isEven(n - 1);
    }

    public static void run() {
        for (int i = 0; i < 5; i++) {
            System.out.println(i + (isEven(i) ? " even" : " odd"));
        }
    }
}
