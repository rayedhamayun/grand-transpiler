public class Prog {
    static Object find(int target, int limit) {
        for (int i = 0; i < limit; i++) {
            if (i * i == target) {
                return i;
            }
        }
        return null;
    }

    static void report(int target) {
        Object root = find(target, 20);
        if (root == null) {
            System.out.println(target + " is not a square");
        } else {
            System.out.println(target + " is " + root + " squared");
        }
    }

    public static void run() {
        report(49);
        report(50);
        report(0);
    }
}
