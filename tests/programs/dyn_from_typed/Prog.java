public class Prog {
    static int length(int a, int b) {
        return a * b;
    }

    static String label(int n) {
        return "#" + n;
    }

    public static void run() {
        int area = length(3, 4);
        String tag = label(area);
        System.out.println(area);
        System.out.println(tag);
    }
}
