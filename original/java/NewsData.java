//
// Decompiled by Jadx - 1050ms
//
package com.namcobandaigames.dragonballtap.apk;

import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

public final class NewsData {
    private String dl_url;
    private String end;
    private String start;
    private String web_url;

    public NewsData(String str) {
        this.dl_url = "";
        this.end = "";
        this.start = "";
        this.web_url = "";
        String[] split = str.split(",");
        if (split[0].length() > 0) {
            this.dl_url = split[0];
        }
        if (split[1].length() > 0) {
            this.start = split[1];
        }
        if (split[2].length() > 0) {
            this.end = split[2];
        }
        if (split.length > 3 && split[3].length() > 0) {
            this.web_url = split[3];
        }
    }

    public boolean checkDate(int i) {
        SimpleDateFormat simpleDateFormat;
        String str = "";
        String str2 = "";
        String str3 = "";
        if (this.start.length() == 0 || this.start.startsWith("0")) {
            return true;
        }
        Date date = new Date();
        if (i == 0) {
            simpleDateFormat = new SimpleDateFormat("yyyy/MM/dd", Locale.JAPANESE);
        } else {
            simpleDateFormat = new SimpleDateFormat("yyyy/MM/dd", Locale.JAPANESE);
        }
        try {
            str = simpleDateFormat.format(date);
            str2 = simpleDateFormat.format(SimpleDateFormat.getDateInstance().parse(this.start));
            if (this.end.length() > 1) {
                str3 = simpleDateFormat.format(SimpleDateFormat.getDateInstance().parse(this.end));
            }
        } catch (Exception e) {
        }
        if (str.compareTo(str2) < 0) {
            return false;
        }
        return str3.length() <= 1 || str.compareTo(str3) <= 0;
    }

    public String getDataURL() {
        return this.dl_url;
    }

    public String getWebURL() {
        return this.web_url;
    }
}
