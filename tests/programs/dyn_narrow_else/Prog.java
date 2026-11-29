public class Prog {
    static String describe(Object v) {
        if (!(v instanceof Integer)) {
            return "not a number";
        } else {
            return "number " + ((Integer) v * 2);
        }
    }

    public static void run() {
        System.out.println(describe(21));
        System.out.println(describe("21"));
        System.out.println(describe(false));
    }
}
