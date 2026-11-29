public class Prog {
    static String calls = "";

    static boolean check(String name, boolean result) {
        calls = calls + name;
        return result;
    }

    public static void run() {
        if (check("a", false) && check("b", true)) {
            calls = calls + "!";
        }
        calls = calls + "|";
        if (check("c", true) || check("d", true)) {
            calls = calls + "!";
        }
        calls = calls + "|";
        boolean x = check("e", true) && (check("f", false) || check("g", true));
        calls = calls + (x ? "T" : "F") + "|";
        int n = 0;
        while (n < 5 && check("" + n, n % 2 == 0)) {
            n++;
        }
        System.out.println(calls);
        System.out.println(n);
    }
}
