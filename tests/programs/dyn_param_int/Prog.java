public class Prog {
    static int square(int n) {
        return n * n;
    }

    static int addAll(int a, int b, int c) {
        return a + b + c;
    }

    public static void run() {
        System.out.println(square(7));
        System.out.println(addAll(1, 2, 3));
        System.out.println(square(addAll(1, 1, 1)));
    }
}
