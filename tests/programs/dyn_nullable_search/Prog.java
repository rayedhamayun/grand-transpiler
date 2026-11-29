public class Prog {
    static int find(int target, int limit) {
        for (int i = 0; i < limit; i++) {
            if (i * i == target) {
                return i;
            }
        }
        return -1;
    }

    static void report(int target) {
        int root = find(target, 20);
        if (root == -1) {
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
