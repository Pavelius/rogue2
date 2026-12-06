#include "bsdata.h"
#include "quest.h"
#include "slice.h"

BSDATAC(job, 200)

job* last_job;

void job::clear() {
	memset(this, 0, sizeof(*this));
	owner = 0xFFFF;
	ally = 0xFFFF;
	enemy = 0xFFFF;
	site = 0xFFFF;
}

job* find_job(short unsigned owner) {
	for(auto& e : bsdata<job>()) {
		if(e && e.owner == owner)
			return &e;
	}
	return 0;
}

void create_job(questn type, short unsigned owner) {
	last_job = bsdata<job>::addz();
	if(!last_job)
		return;
	last_job->clear();
	last_job->type = type;
}