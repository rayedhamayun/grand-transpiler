public class Prog {
    static int percent(int part, int whole) {
        return part * 100 / whole;
    }

    public static int ratio(int done, int total) {
        return percent(done, total);
    }

    public static int scaled(int x) {
        return x * 4 - 1;
    }

    public static void run() {
        System.out.println(percent(1, 4));
    }
}
